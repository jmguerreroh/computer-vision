/**
 * @file main.cpp
 * @brief Structure from motion with two frames of a single camera, measured
 *        against the real motion and the real depth
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - Recovering how a camera moved from two of its images: ORB matches, the
 *   essential matrix with RANSAC, and its split into a rotation and a translation
 * - Triangulating the matches to get the 3D points of the scene
 * - The scale ambiguity: from the images alone, a small scene seen from nearby and
 *   a large one seen from far away are the same. The translation comes out with
 *   length 1, and the size of everything else is relative to it. One known
 *   distance fixes the scale; here it is the depth of a sensor
 *
 * Data: two frames of freiburg1_desk, from the TUM RGB-D benchmark (Sturm et
 * al., IROS 2012), CC BY 4.0. They are half a second apart, and they are in the
 * repository together with the depth of the first one and the two camera
 * poses that the motion capture measured. The names of the files are time stamps
 * in seconds: with them each image is paired with its depth and with its pose.
 *
 * The depth and the poses are only used to fix the scale and to measure the
 * errors. The motion and the points come from the two color images.
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
// TUM's calibration of the freiburg1 Kinect (color camera), as in 15_05
const cv::Matx33d K(517.3, 0.0, 318.6, 0.0, 516.5, 255.3, 0.0, 0.0, 1.0);
const cv::Vec<double, 5> DIST(0.2624, -0.9531, -0.0054, 0.0026, 1.1633);
constexpr double DEPTH_FACTOR = 5000.0;  // depth PNG units per meter
constexpr double MAX_DT = 0.02;          // s, to pair an image, its depth and its pose
constexpr float RATIO = 0.8f;            // Lowe's ratio test (chapter 13)
constexpr double RANSAC_CONFIDENCE = 0.999;
constexpr double RANSAC_PX = 1.0;        // distance to the epipolar line
constexpr size_t MIN_MATCHES = 8;
}

/** @brief Pose of the camera in the world: X_world = R X_camera + position */
struct Pose
{
  cv::Matx33d R;
  cv::Vec3d position;
};

/** @brief Time stamp of a TUM file: its name without folder or extension, or -1 */
double stampOf(const std::string & path)
{
  const size_t slash = path.find_last_of("/\\");
  std::istringstream name(slash == std::string::npos ? path : path.substr(slash + 1));
  double stamp;
  return name >> stamp ? stamp : -1.0;
}

/**
 * @brief Looks for the pose closest in time to an image
 * @param path File in TUM format: "timestamp tx ty tz qx qy qz qw" per line
 * @return False if there is no pose within MAX_DT
 */
bool readPose(const std::string & path, double stamp, Pose & pose)
{
  std::ifstream file(path);
  std::string line;
  double best = Config::MAX_DT;
  bool found = false;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {continue;}
    std::istringstream values(line);
    double t;
    cv::Vec3d p;
    cv::Vec4d q;  // x, y, z, w
    if (!(values >> t >> p[0] >> p[1] >> p[2] >> q[0] >> q[1] >> q[2] >> q[3])) {continue;}
    if (std::abs(t - stamp) >= best) {continue;}
    best = std::abs(t - stamp);
    found = true;

    // The file has four decimals, so the quaternion is not exactly unit and the
    // matrix would not be exactly a rotation. The angle of a rotation comes
    // from an arc cosine, which is very steep near zero: without this line,
    // the small errors measured below would be wrong
    q /= cv::norm(q);
    const double x = q[0], y = q[1], z = q[2], w = q[3];
    pose.R = cv::Matx33d(
      1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w),
      2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w),
      2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y));
    pose.position = p;
  }
  return found;
}

double degrees(double cosine)
{
  return std::acos(std::clamp(cosine, -1.0, 1.0)) * 180.0 / CV_PI;
}

/** @brief Angle of a rotation matrix, from its trace */
double angleOf(const cv::Matx33d & R)
{
  return degrees((cv::trace(R) - 1.0) / 2.0);
}

double median(std::vector<double> values)
{
  if (values.empty()) {return 0.0;}
  std::nth_element(values.begin(), values.begin() + values.size() / 2, values.end());
  return values[values.size() / 2];
}

/** @brief Point X projected with the pinhole model: K (R X + t), divided by its depth */
cv::Point2d project(const cv::Matx33d & R, const cv::Vec3d & t, const cv::Vec3d & X)
{
  const cv::Vec3d p = Config::K * (R * X + t);
  return {p[0] / p[2], p[1] / p[2]};
}

/** @brief Saves the points in ASCII PLY, as in 15_03 */
bool savePLY(const std::string & path, const std::vector<cv::Vec3d> & points,
  const std::vector<cv::Vec3b> & colors)
{
  std::ofstream out(path);
  out << "ply\nformat ascii 1.0\nelement vertex " << points.size() << "\n"
      << "property float x\nproperty float y\nproperty float z\n"
      << "property uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n";
  for (size_t i = 0; i < points.size(); ++i) {
    // OpenCV keeps the color as BGR and PLY wants RGB
    out << points[i][0] << " " << points[i][1] << " " << points[i][2] << " "
        << static_cast<int>(colors[i][2]) << " " << static_cast<int>(colors[i][1]) << " "
        << static_cast<int>(colors[i][0]) << "\n";
  }
  return static_cast<bool>(out);
}

int main(int argc, char ** argv)
{
  cv::CommandLineParser parser(argc, argv,
    "{help h   | | Show this help message}"
    "{@view1   | ../../data/tum_desk_pair/rgb/1305031466.795604.png | First image}"
    "{@view2   | ../../data/tum_desk_pair/rgb/1305031467.295846.png | Second image}"
    "{depth    | ../../data/tum_desk_pair/depth/1305031466.784300.png | Depth of the first image}"
    "{gt       | ../../data/tum_desk_pair/groundtruth.txt | Camera poses, in TUM format}"
    "{features | 3000 | ORB features per image}"
    "{out      | two_view_cloud.ply | Where to save the cloud}");
  parser.about("Two-view reconstruction, or structure from motion (chapter 15)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string path1 = parser.get<std::string>("@view1");
  const std::string path2 = parser.get<std::string>("@view2");
  const std::string depth_path = parser.get<std::string>("depth");
  const std::string gt_path = parser.get<std::string>("gt");
  const std::string out_path = parser.get<std::string>("out");
  const int n_features = parser.get<int>("features");
  // Without this, a malformed value (--features=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  const cv::Mat color1 = cv::imread(path1, cv::IMREAD_COLOR);
  const cv::Mat color2 = cv::imread(path2, cv::IMREAD_COLOR);
  const cv::Mat gray1 = cv::imread(path1, cv::IMREAD_GRAYSCALE);
  const cv::Mat gray2 = cv::imread(path2, cv::IMREAD_GRAYSCALE);
  if (gray1.empty() || gray2.empty()) {
    std::cerr << "Error: Could not open or find the images!" << std::endl;
    std::cerr << "Paths: " << path1 << ", " << path2 << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // 1. Matches between the two images
  // ========================================
  cv::Ptr<cv::ORB> orb = cv::ORB::create(n_features);
  std::vector<cv::KeyPoint> keypoints1, keypoints2;
  cv::Mat descriptors1, descriptors2;
  orb->detectAndCompute(gray1, cv::noArray(), keypoints1, descriptors1);
  orb->detectAndCompute(gray2, cv::noArray(), keypoints2, descriptors2);

  std::vector<std::vector<cv::DMatch>> knn;
  if (!descriptors1.empty() && !descriptors2.empty()) {
    cv::BFMatcher(cv::NORM_HAMMING).knnMatch(descriptors1, descriptors2, knn, 2);
  }
  std::vector<cv::Point2f> pixels1, pixels2;  // where the images were read
  for (const auto & m : knn) {
    if (m.size() == 2 && m[0].distance < Config::RATIO * m[1].distance) {
      pixels1.push_back(keypoints1[m[0].queryIdx].pt);
      pixels2.push_back(keypoints2[m[0].trainIdx].pt);
    }
  }
  std::cout << "Matches after the ratio test: " << pixels1.size() << std::endl;
  if (pixels1.size() < Config::MIN_MATCHES) {
    std::cerr << "Error: too few matches to estimate the motion" << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // 2. Motion of the camera: X2 = R X1 + t
  // ========================================

  // Epipolar lines are straight only without distortion. Passing K again as the
  // last argument returns pixels, so the threshold of RANSAC is in pixels too
  std::vector<cv::Point2f> ideal1, ideal2;
  cv::undistortPoints(pixels1, ideal1, Config::K, Config::DIST, cv::noArray(), Config::K);
  cv::undistortPoints(pixels2, ideal2, Config::K, Config::DIST, cv::noArray(), Config::K);

  cv::Mat mask;
  const cv::Mat E = cv::findEssentialMat(ideal1, ideal2, Config::K, cv::RANSAC,
    Config::RANSAC_CONFIDENCE, Config::RANSAC_PX, mask);
  if (E.rows != 3) {
    std::cerr << "Error: no essential matrix fits the matches" << std::endl;
    return EXIT_FAILURE;
  }
  const int inliers = cv::countNonZero(mask);

  // The essential matrix admits four motions. recoverPose triangulates with
  // each of them and keeps the one that leaves the points in front of both cameras;
  // it takes out of the mask the points that are not
  cv::Mat R_mat, t_mat;
  const int in_front = cv::recoverPose(E, ideal1, ideal2, Config::K, R_mat, t_mat, mask);
  const cv::Matx33d R(R_mat);
  const cv::Vec3d t(t_mat);
  std::cout << "RANSAC inliers: " << inliers << ", in front of both cameras: " << in_front
            << std::endl;

  std::vector<size_t> kept;
  std::vector<cv::Point2f> used1, used2;
  for (size_t i = 0; i < ideal1.size(); ++i) {
    if (mask.at<uchar>(static_cast<int>(i))) {
      kept.push_back(i);
      used1.push_back(ideal1[i]);
      used2.push_back(ideal2[i]);
    }
  }
  if (kept.empty()) {
    std::cerr << "Error: no point is in front of the two cameras" << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // 3. The points of the scene
  // ========================================

  // The first camera is the origin: P1 = K [I | 0] and P2 = K [R | t]
  cv::Matx34d Rt1 = cv::Matx34d::eye(), Rt2;
  cv::hconcat(R_mat, t_mat, Rt2);
  cv::Mat homogeneous;
  cv::triangulatePoints(cv::Mat(Config::K * Rt1), cv::Mat(Config::K * Rt2), used1, used2,
    homogeneous);
  homogeneous.convertTo(homogeneous, CV_64F);

  std::vector<cv::Vec3d> points;
  double squares = 0;  // of the distance between each pixel and its point projected
  for (int i = 0; i < homogeneous.cols; ++i) {
    const cv::Vec4d h = homogeneous.col(i);
    const cv::Vec3d X(h[0] / h[3], h[1] / h[3], h[2] / h[3]);
    points.push_back(X);
    const cv::Point2d error1 = project(cv::Matx33d::eye(), {0, 0, 0}, X) - cv::Point2d(used1[i]);
    const cv::Point2d error2 = project(R, t, X) - cv::Point2d(used2[i]);
    squares += error1.dot(error1) + error2.dot(error2);
  }
  std::cout << cv::format("Reprojection error (RMS): %.2f px",
                          std::sqrt(squares / (2.0 * points.size()))) << std::endl;

  // ========================================
  // 4. The motion against the motion capture
  // ========================================
  std::cout << cv::format("Length of the estimated translation: %.3f, with no unit",
                          cv::norm(t)) << std::endl;
  Pose pose1, pose2;
  double baseline = 0;
  if (readPose(gt_path, stampOf(path1), pose1) && readPose(gt_path, stampOf(path2), pose2)) {
    // The same motion as recoverPose, from the two poses in the world
    const cv::Matx33d R_true = pose2.R.t() * pose1.R;
    const cv::Vec3d t_true = pose2.R.t() * (pose1.position - pose2.position);
    baseline = cv::norm(t_true);
    std::cout << cv::format("Rotation: %.1f degrees, estimated with an error of %.2f degrees",
                            angleOf(R_true), angleOf(R * R_true.t())) << std::endl;
    // Only the direction can be compared: the length of t is always 1
    std::cout << cv::format("Direction of the translation: error of %.1f degrees",
                            degrees(t.dot(t_true) / (cv::norm(t) * baseline))) << std::endl;
  } else {
    std::cout << "No pose for these images in " << gt_path << ": the motion is not measured"
              << std::endl;
  }

  // ========================================
  // 5. The scale: how many meters is one unit of the reconstruction
  // ========================================
  const cv::Mat depth = cv::imread(depth_path, cv::IMREAD_UNCHANGED);
  const bool has_depth = depth.type() == CV_16U && depth.size() == gray1.size() &&
    std::abs(stampOf(depth_path) - stampOf(path1)) < Config::MAX_DT;
  double scale = 1.0;
  if (has_depth) {
    // The depth image is registered to the color one as it was read, distortion
    // included. That is why it is looked up at the original pixel
    std::vector<double> measured(points.size(), 0.0), ratios, errors;
    for (size_t i = 0; i < points.size(); ++i) {
      const cv::Point pixel(cvRound(pixels1[kept[i]].x), cvRound(pixels1[kept[i]].y));
      if (cv::Rect(cv::Point(), depth.size()).contains(pixel)) {
        measured[i] = depth.at<ushort>(pixel) / Config::DEPTH_FACTOR;  // 0: no measurement
      }
      if (measured[i] > 0) {
        ratios.push_back(measured[i] / points[i][2]);
      }
    }
    // The median, because a few points have a wrong depth: the sensor fails at
    // the edges of the objects, which is where many corners are
    if (!ratios.empty()) {
      scale = median(ratios);
    }
    for (size_t i = 0; i < points.size(); ++i) {
      if (measured[i] > 0) {
        errors.push_back(std::abs(scale * points[i][2] - measured[i]) / measured[i]);
      }
      points[i] *= scale;
    }
    std::cout << cv::format("Scale from the depth of %zu points: 1 unit = %.3f m",
                            ratios.size(), scale) << std::endl;
    if (baseline > 0) {
      std::cout << cv::format("Real distance between the two cameras: %.3f m", baseline)
                << std::endl;
    }
    std::cout << cv::format("Median depth error with that scale: %.1f %%",
                            100.0 * median(errors)) << std::endl;
  } else {
    std::cout << "No depth for the first image: the cloud has no unit" << std::endl;
  }

  // ========================================
  // Output: the cloud, the matches and the depth of each point
  // ========================================
  std::vector<cv::Vec3b> colors;
  for (size_t i : kept) {
    colors.push_back(color1.at<cv::Vec3b>(cv::Point(cvRound(pixels1[i].x),
                                                    cvRound(pixels1[i].y))));
  }
  if (!savePLY(out_path, points, colors)) {
    std::cerr << "Error: Could not write " << out_path << std::endl;
    return EXIT_FAILURE;
  }
  std::cout << "Saved " << out_path << " with " << points.size() << " points" << std::endl;

  // From the nearest tenth of the points to the farthest one, in the colors of the
  // map: a single distant point would otherwise use up the whole scale
  std::vector<double> sorted;
  for (const cv::Vec3d & X : points) {sorted.push_back(X[2]);}
  std::sort(sorted.begin(), sorted.end());
  const double near = sorted[sorted.size() / 10], far = sorted[sorted.size() * 9 / 10];
  cv::Mat levels(1, static_cast<int>(points.size()), CV_8U), palette;
  for (size_t i = 0; i < points.size(); ++i) {
    levels.at<uchar>(static_cast<int>(i)) = cv::saturate_cast<uchar>(
      255.0 * (far - points[i][2]) / std::max(far - near, 1e-9));
  }
  cv::applyColorMap(levels, palette, cv::COLORMAP_TURBO);

  cv::Mat pair, by_depth = color1.clone();
  cv::hconcat(color1, color2, pair);
  const cv::Point2f shift(static_cast<float>(color1.cols), 0);
  for (size_t i = 0; i < points.size(); ++i) {
    const cv::Vec3b c = palette.at<cv::Vec3b>(static_cast<int>(i));
    const cv::Scalar color(c[0], c[1], c[2]);
    const cv::Point2f p1 = pixels1[kept[i]], p2 = pixels2[kept[i]] + shift;
    if (i % 4 == 0) {  // one out of four: with all of them nothing can be seen
      cv::line(pair, p1, p2, color, 1, cv::LINE_AA);
    }
    cv::circle(pair, p1, 3, color, 1, cv::LINE_AA);
    cv::circle(pair, p2, 3, color, 1, cv::LINE_AA);
    cv::circle(by_depth, p1, 4, color, cv::FILLED, cv::LINE_AA);
  }
  const std::string unit = has_depth ? " m" : " units";
  cv::putText(by_depth, cv::format("red: %.2f", near) + unit + cv::format(", blue: %.2f", far) +
              unit, {10, 25}, cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 255), 2,
              cv::LINE_AA);
  cv::imshow("Matches that agree with the motion", pair);
  cv::imshow("Depth of the triangulated points", by_depth);
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
