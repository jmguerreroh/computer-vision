/**
 * @file main.cpp
 * @brief RGB-D visual odometry (ORB + PnP) on a TUM RGB-D sequence, with its
 *        error against the motion-capture ground truth
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - The visual odometry pipeline frame after frame: ORB features, matching
 *   with the ratio test, 3D points from the previous frame's depth, and the
 *   motion as a PnP problem solved with cv::solvePnPRansac (the 3D-2D case)
 * - Composing the relative motions into a trajectory, and why that drifts
 * - The absolute trajectory error (ATE): align the estimate with the ground
 *   truth by the best rigid transform, then take the RMSE of the positions
 *
 * Data: freiburg1_desk from the TUM RGB-D benchmark (Sturm et al., IROS 2012),
 * CC BY 4.0: a hand-held Kinect moving over a desk, 23 s, with the camera
 * pose measured by a motion-capture system. It is not in the repository
 * (about 350 MB): run 'bash download_data.sh' in this folder once.
 *
 * The depth images of freiburg1 are already registered to the color ones,
 * so a pixel (u, v) has its depth at the same (u, v), stored in units of
 * 1/5000 m. The intrinsics and distortion are the ones TUM gives for fr1.
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
const char * SEQUENCE = "../../data/tum_rgbd/rgbd_dataset_freiburg1_desk";
// TUM's calibration of the freiburg1 Kinect (color camera)
const cv::Matx33d K(517.3, 0.0, 318.6, 0.0, 516.5, 255.3, 0.0, 0.0, 1.0);
const cv::Vec<double, 5> DIST(0.2624, -0.9531, -0.0054, 0.0026, 1.1633);
constexpr double DEPTH_FACTOR = 5000.0;  // depth PNG units per meter
constexpr double MIN_DEPTH = 0.1, MAX_DEPTH = 4.0;  // m, trusted range
constexpr double MAX_DT = 0.02;          // s, to pair color, depth, truth
constexpr float RATIO = 0.8f;            // Lowe's ratio test (chapter 13)
constexpr double REPROJ_PX = 3.0;        // RANSAC inlier threshold
constexpr int MIN_INLIERS = 8;
constexpr int PLOT = 420;                // side of the trajectory panel, px
}

/** @brief Reads a TUM list file: "timestamp rest...", skipping comments */
std::vector<std::pair<double, std::string>> readList(const std::string & path)
{
  std::vector<std::pair<double, std::string>> out;
  std::ifstream f(path);
  std::string line;
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#') {continue;}
    std::istringstream ss(line);
    double t;
    std::string rest;
    ss >> t;
    std::getline(ss >> std::ws, rest);
    out.emplace_back(t, rest);
  }
  return out;
}

/** @brief Index of the entry closest in time, or -1 if further than MAX_DT */
int closest(const std::vector<double> & times, double t)
{
  // The times are sorted: the closest one is either the first not before t or the
  // one just before it
  const auto it = std::lower_bound(times.begin(), times.end(), t);
  int best = -1;
  double best_dt = Config::MAX_DT;
  for (auto j : {it - times.begin() - 1, it - times.begin()}) {
    if (j >= 0 && j < static_cast<long>(times.size()) && std::abs(times[j] - t) < best_dt) {
      best_dt = std::abs(times[j] - t);
      best = static_cast<int>(j);
    }
  }
  return best;
}

/** @brief Features of one frame, and its depth in meters */
struct Frame
{
  double stamp;
  cv::Mat gray, depth;
  std::vector<cv::KeyPoint> keypoints;
  cv::Mat descriptors;
};

/**
 * @brief Best rigid transform (no scale: RGB-D is metric) taking A onto B
 *
 * The Kabsch/Umeyama solution of chapter 15: center both sets, SVD of the
 * cross-covariance, and the sign fix that keeps it a rotation.
 */
void alignRigid(const std::vector<cv::Point3d> & A, const std::vector<cv::Point3d> & B,
  cv::Matx33d & R, cv::Vec3d & t)
{
  cv::Point3d ca(0, 0, 0), cb(0, 0, 0);
  for (size_t i = 0; i < A.size(); ++i) {ca += A[i]; cb += B[i];}
  ca *= 1.0 / A.size();
  cb *= 1.0 / B.size();
  // Cross-covariance of the two centered sets
  cv::Matx33d H = cv::Matx33d::zeros();
  for (size_t i = 0; i < A.size(); ++i) {
    const cv::Vec3d a = A[i] - ca, b = B[i] - cb;
    H += a * b.t();
  }
  cv::Mat w, u, vt;
  cv::SVD::compute(H, w, u, vt);
  cv::Matx33d U(u), Vt(vt);
  // A determinant of -1 would be a reflection: flipping the last axis avoids it
  cv::Matx33d S = cv::Matx33d::eye();
  S(2, 2) = cv::determinant(Vt.t() * U.t()) < 0 ? -1.0 : 1.0;
  R = Vt.t() * S * U.t();
  // The translation is what is left once the centroid of A has been rotated
  t = cv::Vec3d(cb) - R * cv::Vec3d(ca);
}

int main(int argc, char ** argv)
{
  cv::CommandLineParser parser(argc, argv,
    "{help h   |      | Show this help message}"
    "{@folder  |      | TUM sequence folder (default: freiburg1_desk in data/tum_rgbd)}"
    "{features | 1000 | ORB features per frame}"
    "{frames   | 0    | Frames to process (0 = all)}"
    "{no-view  |      | Do not show the frames while running, only the result}");
  parser.about("RGB-D visual odometry on a TUM RGB-D sequence (chapter 15)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  std::string folder = parser.get<std::string>("@folder");
  if (folder.empty()) {folder = Config::SEQUENCE;}
  const int n_features = parser.get<int>("features");
  const int max_frames = parser.get<int>("frames");
  const bool view = !parser.has("no-view");
  // Without this, a malformed value (--features=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  if (n_features < 1 || max_frames < 0) {
    std::cerr << "Error: --features must be 1 or more, and --frames 0 (all) or more."
              << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // The sequence: color, depth and ground truth paired by time stamp
  // ========================================
  const auto rgb = readList(folder + "/rgb.txt");
  const auto depth = readList(folder + "/depth.txt");
  const auto truth_lines = readList(folder + "/groundtruth.txt");
  if (rgb.empty() || depth.empty() || truth_lines.empty()) {
    std::cerr << "Error: no TUM sequence in " << folder << ".\n"
              << "Download it once with 'bash download_data.sh' in the folder of this "
              << "example (15_3d_and_point_clouds/15_05_visual_odometry)." << std::endl;
    return EXIT_FAILURE;
  }
  std::vector<double> depth_times, truth_times;
  for (const auto & d : depth) {depth_times.push_back(d.first);}
  std::vector<cv::Point3d> truth_pos;
  for (const auto & g : truth_lines) {
    std::istringstream ss(g.second);
    cv::Point3d p;
    ss >> p.x >> p.y >> p.z;
    truth_times.push_back(g.first);
    truth_pos.push_back(p);
  }

  // Loads color image i with the depth image closest in time (the camera does not
  // take both at once) and extracts its ORB features. False if there is none
  cv::Ptr<cv::ORB> orb = cv::ORB::create(n_features);
  cv::BFMatcher matcher(cv::NORM_HAMMING);
  auto load = [&](size_t i, Frame & f) {
      const int j = closest(depth_times, rgb[i].first);
      if (j < 0) {return false;}
      f.stamp = rgb[i].first;
      f.gray = cv::imread(folder + "/" + rgb[i].second, cv::IMREAD_GRAYSCALE);
      cv::Mat raw = cv::imread(folder + "/" + depth[j].second, cv::IMREAD_UNCHANGED);
      if (f.gray.empty() || raw.empty()) {return false;}
      raw.convertTo(f.depth, CV_64F, 1.0 / Config::DEPTH_FACTOR);
      orb->detectAndCompute(f.gray, cv::noArray(), f.keypoints, f.descriptors);
      return true;
    };

  // ========================================
  // Visual odometry, frame after frame
  // ========================================
  cv::Matx44d pose = cv::Matx44d::eye();   // camera 0 -> camera k
  std::vector<double> stamps;
  std::vector<cv::Point3d> estimate;
  Frame prev, cur;
  size_t first = 0;
  // The first usable frame is the origin of the trajectory
  while (first < rgb.size() && !load(first, prev)) {++first;}
  stamps.push_back(prev.stamp);
  estimate.emplace_back(0, 0, 0);
  int failures = 0;
  double inlier_sum = 0;
  int inlier_min = 1 << 30, steps = 0;
  const size_t last = max_frames > 0 ? std::min(rgb.size(), first + max_frames) : rgb.size();

  for (size_t i = first + 1; i < last; ++i) {
    if (!load(i, cur)) {continue;}
    // 1. Associate: ORB descriptors and the ratio test
    std::vector<std::vector<cv::DMatch>> knn;
    matcher.knnMatch(prev.descriptors, cur.descriptors, knn, 2);
    // 2. 3D points from the PREVIOUS frame's depth, 2D points in the current
    std::vector<cv::Point2f> pixels_prev, pixels_cur;
    std::vector<double> z_prev;
    for (const auto & m : knn) {
      if (m.size() < 2 || m[0].distance >= Config::RATIO * m[1].distance) {continue;}
      const cv::Point2f p = prev.keypoints[m[0].queryIdx].pt;
      const int u = cvRound(p.x), v = cvRound(p.y);
      if (u < 0 || v < 0 || u >= prev.depth.cols || v >= prev.depth.rows) {continue;}
      const double z = prev.depth.at<double>(v, u);
      if (z < Config::MIN_DEPTH || z > Config::MAX_DEPTH) {continue;}
      pixels_prev.push_back(p);
      pixels_cur.push_back(cur.keypoints[m[0].trainIdx].pt);
      z_prev.push_back(z);
    }
    bool ok = pixels_prev.size() >= static_cast<size_t>(Config::MIN_INLIERS);
    std::vector<int> inliers;
    if (ok) {
      // Back-project with the distortion removed: normalized (x, y) times z
      std::vector<cv::Point2f> normalized;
      cv::undistortPoints(pixels_prev, normalized, Config::K, Config::DIST);
      std::vector<cv::Point3f> object;
      for (size_t k = 0; k < normalized.size(); ++k) {
        object.emplace_back(normalized[k].x * z_prev[k], normalized[k].y * z_prev[k], z_prev[k]);
      }
      // 3. The motion as a PnP problem, with RANSAC against wrong matches
      cv::Vec3d rvec, tvec;
      ok = cv::solvePnPRansac(object, pixels_cur, Config::K, Config::DIST, rvec, tvec, false,
          300, Config::REPROJ_PX, 0.99, inliers, cv::SOLVEPNP_EPNP) &&
        inliers.size() >= static_cast<size_t>(Config::MIN_INLIERS);
      if (ok) {
        std::vector<cv::Point3f> obj_in;
        std::vector<cv::Point2f> img_in;
        for (int k : inliers) {obj_in.push_back(object[k]); img_in.push_back(pixels_cur[k]);}
        cv::solvePnPRefineLM(obj_in, img_in, Config::K, Config::DIST, rvec, tvec);
        cv::Matx33d R;
        cv::Rodrigues(rvec, R);
        // PnP gives X_cur = R X_prev + t: the previous camera seen from the
        // current one. The trajectory needs the inverse, composed on the right
        cv::Matx44d T = cv::Matx44d::eye();
        for (int r = 0; r < 3; ++r) {
          for (int c = 0; c < 3; ++c) {T(r, c) = R(r, c);}
          T(r, 3) = tvec[r];
        }
        // 4. Compose
        pose = pose * T.inv();
        inlier_sum += inliers.size();
        inlier_min = std::min(inlier_min, static_cast<int>(inliers.size()));
        ++steps;
      }
    }
    if (!ok) {++failures;}  // the pose stays where it was
    stamps.push_back(cur.stamp);
    estimate.emplace_back(pose(0, 3), pose(1, 3), pose(2, 3));

    if (view) {
      cv::Mat shown;
      cv::cvtColor(cur.gray, shown, cv::COLOR_GRAY2BGR);
      for (int k : inliers) {
        cv::line(shown, pixels_prev[k], pixels_cur[k], cv::Scalar(0, 200, 0), 1, cv::LINE_AA);
        cv::circle(shown, pixels_cur[k], 2, cv::Scalar(0, 0, 255), cv::FILLED);
      }
      cv::putText(shown, std::to_string(inliers.size()) + " inliers", {10, 25},
        cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 255), 2, cv::LINE_AA);
      cv::imshow("Visual odometry (q to stop)", shown);
      const int key = cv::waitKey(1);
      if (key == 'q' || key == 27) {break;}
    }
    std::swap(prev, cur);
  }

  // ========================================
  // Absolute trajectory error against the motion capture
  // ========================================
  std::vector<cv::Point3d> est_paired, truth_paired;
  for (size_t k = 0; k < stamps.size(); ++k) {
    const int j = closest(truth_times, stamps[k]);
    if (j >= 0) {est_paired.push_back(estimate[k]); truth_paired.push_back(truth_pos[j]);}
  }
  if (est_paired.size() < 3) {
    std::cerr << "Error: too few frames paired with the ground truth" << std::endl;
    return EXIT_FAILURE;
  }
  cv::Matx33d R;
  cv::Vec3d t;
  // The estimate starts at the origin and the motion capture has its own frame:
  // both trajectories are aligned before measuring. The ATE is the RMS distance
  // left between them
  alignRigid(est_paired, truth_paired, R, t);
  double sq = 0, worst = 0, length = 0;
  std::vector<cv::Point3d> aligned;
  for (size_t k = 0; k < est_paired.size(); ++k) {
    const cv::Vec3d a = R * cv::Vec3d(est_paired[k]) + t;
    aligned.emplace_back(a);
    const double e = cv::norm(a - cv::Vec3d(truth_paired[k]));
    sq += e * e;
    worst = std::max(worst, e);
    if (k > 0) {length += cv::norm(truth_paired[k] - truth_paired[k - 1]);}
  }
  const double ate = std::sqrt(sq / est_paired.size());
  std::cout << std::fixed << std::setprecision(3)
            << stamps.size() << " frames, " << failures << " without a motion estimate; "
            << std::setprecision(0) << (steps ? inlier_sum / steps : 0.0)
            << " PnP inliers per frame on average (min " << (steps ? inlier_min : 0) << ")\n"
            << std::setprecision(2) << "Path length (ground truth): " << length << " m\n"
            << std::setprecision(3) << "ATE: RMSE " << ate << " m, worst " << worst << " m ("
            << std::setprecision(1) << 100.0 * ate / length << " % of the path)" << std::endl;

  // ========================================
  // Visualization: both trajectories from above (x and y of the motion
  // capture frame, where this sequence moves most; z is the height)
  // ========================================
  double xmin = 1e9, xmax = -1e9, ymin = 1e9, ymax = -1e9;
  for (const auto & p : truth_paired) {
    xmin = std::min(xmin, p.x); xmax = std::max(xmax, p.x);
    ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y);
  }
  const double span = std::max(xmax - xmin, ymax - ymin) * 1.15;
  const double s = (Config::PLOT - 40) / span;
  auto px = [&](const cv::Point3d & p) {
      return cv::Point(static_cast<int>(20 + (p.x - xmin + 0.07 * span) * s),
               static_cast<int>(Config::PLOT - 20 - (p.y - ymin + 0.07 * span) * s));
    };
  cv::Mat plot(Config::PLOT, Config::PLOT, CV_8UC3, cv::Scalar(255, 255, 255));
  for (size_t k = 1; k < aligned.size(); ++k) {
    cv::line(plot, px(truth_paired[k - 1]), px(truth_paired[k]), cv::Scalar(80, 170, 40), 3,
      cv::LINE_AA);
    cv::line(plot, px(aligned[k - 1]), px(aligned[k]), cv::Scalar(40, 40, 200), 1, cv::LINE_AA);
  }
  cv::putText(plot, "ground truth", {10, 22}, cv::FONT_HERSHEY_SIMPLEX, 0.55,
    cv::Scalar(80, 170, 40), 2, cv::LINE_AA);
  cv::putText(plot, "visual odometry (aligned)", {10, 44}, cv::FONT_HERSHEY_SIMPLEX, 0.55,
    cv::Scalar(40, 40, 200), 2, cv::LINE_AA);
  cv::imshow("Trajectory from above (any key to quit)", plot);
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
