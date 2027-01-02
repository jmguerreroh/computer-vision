/**
 * @file main.cpp
 * @brief Sensor fusion with an extended Kalman filter: wheels, gyroscope and
 *        visual odometry on a simulated robot
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - The predict / correct cycle of an extended Kalman filter (EKF) written
 *   with cv::Mat, with the Jacobian of a nonlinear motion model
 * - Fusing several sensors, each with its own measurement matrix H, noise R
 *   and rate, by correcting with whichever measurement has just arrived
 * - Why a systematic error (the gyroscope bias) must be part of the state:
 *   treated as noise, the sensor that measures most often wins
 *
 * A robot drives around a 20 x 10 m rectangle and back to its start. Its
 * true velocities are known, and three sensors measure them badly in
 * different ways:
 *   wheels  (50 Hz)  v and w; 2 % scale error, slip in the turns, a bias in w
 *   gyro   (100 Hz)  w; a constant bias left after calibration
 *   visual  (10 Hz)  v and w; no bias, but no data for 15 s (a textureless
 *                    corridor)
 *
 * State (5D, or 6D with the bias):  x = [px, py, theta, v, w (, b)]
 * Motion model over dt:  px' = px + v dt cos(theta)
 *                        py' = py + v dt sin(theta)
 *                        theta' = theta + w dt,  v' = v,  w' = w  (, b' = b)
 * Each sensor measures components of the state (the gyro measures w + b when
 * the bias is in the state), so every H is a selection matrix.
 *
 * The same four runs as the figure of the book's chapter 16 (not the same
 * numbers: the random noise differs), printed and drawn top-down.
 */

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
constexpr double DT = 0.01;            // s, the gyroscope's period
constexpr double SPEED = 0.5;          // m/s on the straights
constexpr double TURN_TIME = 3.0;      // s per 90-degree turn
constexpr double SIDE_X = 20.0, SIDE_Y = 10.0;  // m
constexpr int WHEEL_EVERY = 2;         // wheels at 50 Hz
constexpr int VISUAL_EVERY = 10;       // visual odometry at 10 Hz
constexpr double GAP_START = 75.0, GAP_END = 90.0;  // s without visual data
// Sensor errors (what the simulation does)
constexpr double WHEEL_SCALE = 1.02, WHEEL_SLIP = 1.05, WHEEL_BIAS = 0.002;
constexpr double GYRO_BIAS = 0.0015;   // rad/s
// Noise the filter is told about (its R): for the wheels, the error to expect,
// slip included, not the noise of the encoders
constexpr double R_WHEEL_V = 0.03, R_WHEEL_W = 0.2;
constexpr double R_GYRO = 0.02;
constexpr double R_VISUAL_V = 0.01, R_VISUAL_W = 0.005;
constexpr int CANVAS = 760;            // window side, px
}

/** @brief True linear and angular velocity at every step */
struct Route
{
  std::vector<double> v, w;
};

/** @brief The rectangle: four straights, each followed by a 90-degree turn */
Route makeRoute()
{
  Route r;
  for (double side : {Config::SIDE_X, Config::SIDE_Y, Config::SIDE_X, Config::SIDE_Y}) {
    const int n_straight = static_cast<int>(std::lround(side / Config::SPEED / Config::DT));
    const int n_turn = static_cast<int>(std::lround(Config::TURN_TIME / Config::DT));
    r.v.insert(r.v.end(), n_straight, Config::SPEED);
    r.w.insert(r.w.end(), n_straight, 0.0);
    r.v.insert(r.v.end(), n_turn, 0.0);
    r.w.insert(r.w.end(), n_turn, (CV_PI / 2.0) / Config::TURN_TIME);
  }
  return r;
}

/** @brief One measurement: whether it is present at this step, and its values */
struct Measurement
{
  bool present = false;
  cv::Mat z;
};

/** @brief A sensor as the filter sees it: H (for the 5D state), R, data */
struct Sensor
{
  std::string name;
  cv::Mat H, R;
  bool measures_bias = false;          // the gyro: z = w + b
  std::vector<Measurement> data;
};

/**
 * @brief EKF with state [px, py, theta, v, w] or, with_bias, [..., b]
 */
class FusionEKF
{
public:
  explicit FusionEKF(bool with_bias)
  : n_(with_bias ? 6 : 5), with_bias_(with_bias)
  {
    // The robot starts at the origin and at rest. P is small for the pose, which is
    // known, and larger for v and w, which the sensors will correct at once
    x_ = cv::Mat::zeros(n_, 1, CV_64F);
    P_ = cv::Mat::eye(n_, n_, CV_64F) * 1e-4;
    P_.at<double>(3, 3) = P_.at<double>(4, 4) = 1e-2;
    // Process noise: v and w may change (the robot accelerates and turns);
    // the bias drifts very slowly
    Q_ = cv::Mat::zeros(n_, n_, CV_64F);
    Q_.at<double>(3, 3) = 0.05 * 0.05 * Config::DT;
    Q_.at<double>(4, 4) = 0.3 * 0.3 * Config::DT;
    if (with_bias_) {Q_.at<double>(5, 5) = 1e-5 * 1e-5 * Config::DT;}
  }

  /** @brief Prediction: the full nonlinear f for the state, its Jacobian A for P */
  void predict(double dt)
  {
    const double th = x_.at<double>(2), v = x_.at<double>(3), w = x_.at<double>(4);
    x_.at<double>(0) += v * dt * std::cos(th);
    x_.at<double>(1) += v * dt * std::sin(th);
    x_.at<double>(2) += w * dt;
    cv::Mat A = cv::Mat::eye(n_, n_, CV_64F);
    // Row = component of f, column = variable it is differentiated by
    A.at<double>(0, 2) = -v * dt * std::sin(th);
    A.at<double>(0, 3) = dt * std::cos(th);
    A.at<double>(1, 2) = v * dt * std::cos(th);
    A.at<double>(1, 3) = dt * std::sin(th);
    A.at<double>(2, 4) = dt;
    P_ = A * P_ * A.t() + Q_;
  }

  /** @brief Correction with one sensor's measurement */
  void correct(const Sensor & s, const cv::Mat & z)
  {
    // The sensors' H are written for the 5D state; with the bias in the
    // state one column is added, 1 only for the gyroscope (it measures w + b)
    cv::Mat H = s.H;
    if (with_bias_) {
      cv::Mat col = cv::Mat::zeros(H.rows, 1, CV_64F);
      if (s.measures_bias) {col.setTo(1.0);}
      cv::hconcat(s.H, col, H);
    }
    // S: uncertainty of the innovation z - Hx. K: how much of it to believe
    const cv::Mat S = H * P_ * H.t() + s.R;
    const cv::Mat K = P_ * H.t() * S.inv(cv::DECOMP_CHOLESKY);
    x_ += K * (z - H * x_);
    P_ = (cv::Mat::eye(n_, n_, CV_64F) - K * H) * P_;
  }

  cv::Vec3d pose() const
  {
    return {x_.at<double>(0), x_.at<double>(1), x_.at<double>(2)};
  }

  double bias() const {return with_bias_ ? x_.at<double>(5) : 0.0;}

private:
  int n_;
  bool with_bias_;
  cv::Mat x_, P_, Q_;
};

/** @brief Selection matrix: one row per measured component of the 5D state */
cv::Mat selection(std::initializer_list<int> components)
{
  cv::Mat H = cv::Mat::zeros(static_cast<int>(components.size()), 5, CV_64F);
  int row = 0;
  for (int c : components) {H.at<double>(row++, c) = 1.0;}
  return H;
}

/** @brief Diagonal R from the standard deviations */
cv::Mat noise(std::initializer_list<double> sigmas)
{
  cv::Mat R = cv::Mat::zeros(static_cast<int>(sigmas.size()),
      static_cast<int>(sigmas.size()), CV_64F);
  int i = 0;
  for (double s : sigmas) {R.at<double>(i, i) = s * s; ++i;}
  return R;
}

/** @brief Wraps an angle to (-pi, pi] */
double wrap(double a)
{
  return std::atan2(std::sin(a), std::cos(a));
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage. This example builds
  // its own data, so it takes no input file
  cv::CommandLineParser parser(argc, argv,
    "{help h   |        | Show this help message}"
    "{seed     | 7      | Seed of the simulated sensor noise}"
    "{no-gap   |        | Keep the visual odometry on the whole way}"
    "{output o |        | Also save the drawing to this image file}");
  parser.about("Extended Kalman sensor fusion on a simulated robot (chapter 16)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const int seed = parser.get<int>("seed");
  const bool gap = !parser.has("no-gap");
  const std::string output = parser.get<std::string>("output");
  // Without this, a malformed value (--seed=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  // ========================================
  // Ground truth and sensors
  // ========================================
  // The true path comes from integrating the true velocities. The filter never sees
  // it: it is only used to measure the error
  const Route route = makeRoute();
  const int n = static_cast<int>(route.v.size());
  std::vector<cv::Vec3d> truth(n);
  cv::Vec3d p(0, 0, 0);
  double distance = 0.0;
  for (int k = 0; k < n; ++k) {
    p[0] += Config::DT * route.v[k] * std::cos(p[2]);
    p[1] += Config::DT * route.v[k] * std::sin(p[2]);
    p[2] += Config::DT * route.w[k];
    truth[k] = p;
    distance += Config::DT * route.v[k];
  }

  // Every sensor gets the true velocity plus its own defects. The wheels carry a
  // systematic error (scale, slip and bias) that no averaging removes, the gyroscope
  // a constant bias, and the visual odometry only noise
  cv::RNG rng(seed);
  Sensor wheels{"wheels", selection({3, 4}), noise({Config::R_WHEEL_V, Config::R_WHEEL_W}),
    false, std::vector<Measurement>(n)};
  Sensor gyro{"gyro", selection({4}), noise({Config::R_GYRO}), true,
    std::vector<Measurement>(n)};
  Sensor visual{"visual", selection({3, 4}), noise({Config::R_VISUAL_V, Config::R_VISUAL_W}),
    false, std::vector<Measurement>(n)};
  for (int k = 0; k < n; ++k) {
    const double v = route.v[k], w = route.w[k], t = (k + 1) * Config::DT;
    // The loop runs at the rate of the gyroscope, the fastest one; the others only
    // deliver a measurement every so many steps
    if (k % Config::WHEEL_EVERY == 0) {
      wheels.data[k] = {true, (cv::Mat_<double>(2, 1) <<
          Config::WHEEL_SCALE * v + rng.gaussian(0.01),
          Config::WHEEL_SLIP * w + Config::WHEEL_BIAS + rng.gaussian(0.01))};
    }
    gyro.data[k] = {true, (cv::Mat_<double>(1, 1) <<
        w + Config::GYRO_BIAS + rng.gaussian(0.02))};
    const bool blind = gap && t >= Config::GAP_START && t < Config::GAP_END;
    if (k % Config::VISUAL_EVERY == 0 && !blind) {
      visual.data[k] = {true, (cv::Mat_<double>(2, 1) <<
          v * (1.0 + rng.gaussian(0.01)) + rng.gaussian(0.005),
          w + rng.gaussian(0.005))};
    }
  }

  // ========================================
  // The four runs
  // ========================================
  struct Run
  {
    std::string label;
    std::vector<const Sensor *> sensors;
    bool with_bias;
    cv::Scalar color;
    std::vector<cv::Vec3d> estimate;
  };
  std::vector<Run> runs = {
    {"wheels", {&wheels}, false, cv::Scalar(140, 140, 140), {}},
    {"wheels + gyro", {&wheels, &gyro}, false, cv::Scalar(0, 140, 255), {}},
    {"all three, bias as noise", {&wheels, &gyro, &visual}, false,
      cv::Scalar(200, 120, 0), {}},
    {"all three, bias in the state", {&wheels, &gyro, &visual}, true,
      cv::Scalar(40, 40, 200), {}},
  };

  std::cout << "Route: " << std::fixed << std::setprecision(0) << distance << " m in "
            << n * Config::DT << " s; visual odometry "
            << (gap ? "lost between " + std::to_string(static_cast<int>(Config::GAP_START)) +
    " and " + std::to_string(static_cast<int>(Config::GAP_END)) + " s" :
    std::string("on the whole way")) << "\n\n";
  std::cout << std::left << std::setw(30) << "Sensors" << std::right << std::setw(14)
            << "final error" << std::setw(14) << "heading" << std::setw(14)
            << "gyro bias" << "\n";
  for (auto & run : runs) {
    FusionEKF ekf(run.with_bias);
    run.estimate.resize(n);
    for (int k = 0; k < n; ++k) {
      // Predict always, correct only with what has arrived at this step:
      // that is all it takes to fuse sensors running at different rates
      ekf.predict(Config::DT);
      for (const Sensor * s : run.sensors) {
        if (s->data[k].present) {ekf.correct(*s, s->data[k].z);}
      }
      run.estimate[k] = ekf.pose();
    }
    const cv::Vec3d & e = run.estimate.back();
    const cv::Vec3d & g = truth.back();
    const double err = std::hypot(e[0] - g[0], e[1] - g[1]);
    const double heading = wrap(e[2] - g[2]) * 180.0 / CV_PI;
    std::cout << std::left << std::setw(30) << run.label << std::right << std::setprecision(2)
              << std::setw(12) << err << " m" << std::setw(12) << heading << " deg";
    if (run.with_bias) {
      std::cout << std::setprecision(4) << std::setw(14) << ekf.bias()
                << "  (true " << Config::GYRO_BIAS << ")";
    }
    std::cout << "\n";
  }

  // ========================================
  // Visualization: top view of every trajectory
  // ========================================
  cv::Mat canvas(Config::CANVAS, Config::CANVAS, CV_8UC3, cv::Scalar(255, 255, 255));
  const double scale = (Config::CANVAS - 120) / (Config::SIDE_X + 6.0);
  auto toPixel = [&](const cv::Vec3d & q) {
      return cv::Point(static_cast<int>(60 + (q[0] + 3.0) * scale),
               static_cast<int>(Config::CANVAS / 2 + Config::SIDE_Y * scale / 2 -
               q[1] * scale));
    };
  auto drawPath = [&](const std::vector<cv::Vec3d> & path, const cv::Scalar & color, int width) {
      std::vector<cv::Point> pts;
      for (int k = 0; k < n; k += 10) {pts.push_back(toPixel(path[k]));}
      cv::polylines(canvas, pts, false, color, width, cv::LINE_AA);
    };
  drawPath(truth, cv::Scalar(80, 170, 40), 4);
  for (const auto & run : runs) {drawPath(run.estimate, run.color, 2);}
  int y = 30;
  cv::putText(canvas, "ground truth", {20, y}, cv::FONT_HERSHEY_SIMPLEX, 0.6,
    cv::Scalar(80, 170, 40), 2, cv::LINE_AA);
  for (const auto & run : runs) {
    y += 26;
    cv::putText(canvas, run.label, {20, y}, cv::FONT_HERSHEY_SIMPLEX, 0.6, run.color, 2,
      cv::LINE_AA);
  }
  if (!output.empty()) {
    // cv::imwrite throws if the extension is not an image format it knows, and
    // returns false if it cannot write there, as when the folder does not exist
    try {
      if (!cv::imwrite(output, canvas)) {
        std::cerr << "Error: could not write " << output << std::endl;
        return EXIT_FAILURE;
      }
      std::cout << "\nSaved " << output << "\n";
    } catch (const cv::Exception &) {
      std::cerr << "Error: could not write " << output
                << " (use an image extension, e.g. --output=fusion.png)" << std::endl;
      return EXIT_FAILURE;
    }
  }
  cv::imshow("EKF fusion (any key to quit)", canvas);
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
