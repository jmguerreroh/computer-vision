/**
 * @file main.cpp
 * @brief Camera calibration demo - computes intrinsic parameters and lens distortion correction
 * @author José Miguel Guerrero Hernández
 *
 * Images from: https://github.com/niconielsen32/ComputerVision
 */

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <opencv2/calib3d.hpp>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

/**
 * @brief Displays side-by-side comparison of distorted and undistorted images
 * @param title Window title
 * @param distorted Original distorted image
 * @param undistorted Corrected undistorted image
 */
void compareImages(
  const std::string & title, const cv::Mat & distorted, const cv::Mat & undistorted)
{
  // The two views are shown side by side, so each one gets half the screen
  // width. The reduction keeps the aspect ratio and touches only the copy that
  // is displayed, never the images the calibration runs on
  cv::Mat dist_copy, undist_copy;
  cv::resize(distorted, dist_copy, cv::Size(distorted.cols / 2, distorted.rows / 2));
  cv::putText(
    dist_copy, "Original", cv::Point(dist_copy.cols - 100, 15), cv::FONT_HERSHEY_SIMPLEX, 0.5,
    cv::Scalar(0, 0, 0), 2);
  cv::resize(undistorted, undist_copy,
    cv::Size(undistorted.cols / 2, undistorted.rows / 2));
  cv::putText(
    undist_copy, "Undistorted",
    cv::Point(undist_copy.cols - 100, 15),
    cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 0), 2);

  cv::Mat concat;
  cv::hconcat(dist_copy, undist_copy, concat);
  cv::imshow(title, concat);
  cv::waitKey(400);
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@images | ../../data/calibration_images/chessboard_*.png | Glob of the calibration images}"
    "{out o | calibration.yml | Where to write the resulting calibration}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }

  // Get filenames
  std::vector<std::string> file_names;
  const std::string pattern = parser.get<std::string>("@images");
  try {
    cv::glob(pattern, file_names, false);
  } catch (const cv::Exception &) {
    // The folder does not exist: the list stays empty, as when no file matches
  }
  const std::string out_path = parser.get<std::string>("out");

  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  if (file_names.empty()) {
    std::cerr << "No calibration images found: " << pattern << std::endl;
    return EXIT_FAILURE;
  }

  // Pattern size inner corners (cols - width, rows - height)
  cv::Size chess_board_size(24, 17);
  cv::Size square_size(15, 15); // mm

  // Images data
  cv::Mat original, grayscale, undistorted;
  cv::Size frame_size;

  // Generate world coordinates for 3D points assuming Z=0. The board has
  // 25 x 18 fields of 15 x 15 mm
  std::vector<cv::Point3f> chess_board_3d_corners;
  for (int i = 0; i < chess_board_size.height; i++) {
    for (int j = 0; j < chess_board_size.width; j++) {
      chess_board_3d_corners.push_back(
        cv::Point3f(j * square_size.width, i * square_size.height, 0));
    }
  }

  // 2D points (image points). Each image has a vector of 2D points
  std::vector<std::vector<cv::Point2f>> chess_board_2d;
  // 3D points (object points). Each image has a vector of 3D points
  std::vector<std::vector<cv::Point3f>> chess_board_3d;
  // File names for images where the chessboard pattern was successfully found
  std::vector<std::string> calibrated_files;

  // Detect feature points
  for (std::size_t i = 0; i < file_names.size(); i++) {
    std::cout << "[" << (i + 1) << "/" << file_names.size() << "] "
              << std::string(file_names[i]) << std::endl;

    // Read in the image
    original = cv::imread(file_names[i]);
    if (original.empty()) {
      std::cerr << "Error: could not read " << file_names[i] << std::endl;
      continue;
    }
    frame_size = original.size();
    cv::cvtColor(original, grayscale, cv::COLOR_BGR2GRAY);

    // Find chessboard corners
    std::vector<cv::Point2f> corners;
    bool pattern_found = cv::findChessboardCorners(
      grayscale,                      // Input: Grayscale image
      chess_board_size,               // Input: inner corners as cv::Size(width, height),
                                      // that is (corners per row, corners per column)
      corners,                        // Output: Detected 2D corner points
      cv::CALIB_CB_ADAPTIVE_THRESH |  // Input: Optional flags for optimization
      cv::CALIB_CB_NORMALIZE_IMAGE |
      cv::CALIB_CB_FAST_CHECK
    );

    // If pattern found
    if (pattern_found) {
      // Refine corner accuracy
      cv::cornerSubPix(
        grayscale,        // Input grayscale image (single-channel)
        corners,          // Initial corner coordinates to refine
        cv::Size(11, 11), // Half-size of the search window (the window is 23x23 pixels)
        cv::Size(-1, -1), // Half-size of the dead region (-1,-1 means no dead region)
        cv::TermCriteria(
          cv::TermCriteria::EPS |
          cv::TermCriteria::MAX_ITER, // Stop when accuracy or max iterations reached
          30,             // Maximum number of iterations
          0.001           // Accuracy threshold for stopping (sub-pixel)
      ));

      // Save 2D and 3D points
      chess_board_2d.push_back(corners);
      chess_board_3d.push_back(chess_board_3d_corners);
      // Save file name for display and reprojection error analysis
      calibrated_files.push_back(file_names[i]);

      // Display
      cv::drawChessboardCorners(original, chess_board_size, corners, pattern_found);
      cv::resize(original, original, cv::Size(original.cols / 2, original.rows / 2));
      cv::imshow("chessboard detection", original);
      cv::waitKey(400);
    } else {
      std::cerr << "Warning: chessboard pattern not found in " << file_names[i] << std::endl;
    }
  }

  // Intrinsic camera matrix
  //    fx: focal length in x direction
  //    fy: focal length in y direction
  //    cx: principal point x
  //    cy: principal point y
  cv::Matx33f K(cv::Matx33f::eye());

  // distortion coefficients (k1, k2, p1, p2, k3):
  //    k1: radial distortion coefficient first order
  //    k2: radial distortion coefficient second order
  //    p1: tangential distortion coefficient vertical deviation (p1 * (r^2 + 2y^2) in y)
  //    p2: tangential distortion coefficient horizontal deviation (p2 * (r^2 + 2x^2) in x)
  //    k3: radial distortion coefficient third order
  cv::Vec<float, 5> dist_coeffs(0, 0, 0, 0, 0);

  // rvecs and tvecs are the rotation and translation vectors for each view
  std::vector<cv::Mat> rvecs, tvecs;

  // Flags for calibration. Each flag REMOVES one unknown from the
  // optimization; with few or low-quality views, fixing parameters that
  // are close to their ideal value makes the estimate more stable:
  int flags = cv::CALIB_FIX_ASPECT_RATIO |    // fx = fy (square pixels assumed)
    cv::CALIB_FIX_K3 |                        // k3 only matters for wide-angle lenses
    cv::CALIB_ZERO_TANGENT_DIST |             // modern lenses are well centered
    cv::CALIB_FIX_PRINCIPAL_POINT;            // assume optical center = image center

  if (chess_board_2d.size() < 2) {
    std::cerr << "Not enough images for calibration" << std::endl;
    return EXIT_FAILURE;
  }

  std::cout << "Calibrating..." << std::endl;
  // Calibrate the camera using the detected 2D and 3D points.
  // The return value is the RMS reprojection error in pixels: the root of the
  // mean SQUARED distance between the detected corners and the same corners
  // re-projected with the estimated parameters. Below 1 px it is
  // good for most uses, and below ~0.5 px, excellent.
  double error = cv::calibrateCamera(
    chess_board_3d,  // 3D points (object points) in the world coordinate system
    chess_board_2d,  // 2D points: their pixel coordinates in each image
    frame_size,      // Image size (width, height)
    K,               // Output intrinsic matrix (3x3)
    dist_coeffs,     // Output distortion coefficients (radial & tangential)
    rvecs,           // Output rotation vectors (3x1) one for each view
    tvecs,           // Output translation vectors (3x1) one for each view
    flags            // Flags (optional)
  );

  std::cout << "Reprojection error = " << error << "\nK =\n"
            << K << "\ndist_coeffs =\n"
            << dist_coeffs << std::endl;

  // ========================================
  // Per-view reprojection error
  // ========================================
  // The value returned by calibrateCamera is a GLOBAL RMS and, like any single
  // figure, it hides what happens in the extreme cases. Recomputing the
  // error image by image is the most useful check of the whole process: it
  // tells WHICH captures are dragging the calibration down. The usual causes
  // are visible in the image itself -- motion blur, an out-of-focus board, a
  // reflection over part of the pattern, or an angle so extreme that the far
  // corners are detected badly.
  auto perViewErrors = [&](const cv::Matx33f & Km, const cv::Vec<float, 5> & Dm,
                           const std::vector<cv::Mat> & rv,
                           const std::vector<cv::Mat> & tv) {
      std::vector<double> errors(chess_board_3d.size());
      for (std::size_t i = 0; i < chess_board_3d.size(); i++) {
        std::vector<cv::Point2f> projected;
        cv::projectPoints(chess_board_3d[i], rv[i], tv[i], Km, Dm, projected);
        errors[i] = cv::norm(chess_board_2d[i], projected, cv::NORM_L2) /
          std::sqrt(static_cast<double>(projected.size()));
      }
      return errors;
    };

  const std::vector<double> view_errors = perViewErrors(K, dist_coeffs, rvecs, tvecs);

  // Views above this error are considered unusable. It is not a magic
  // number: it simply sits well above the error of a good view (~0.3 px)
  // and well below that of a spoiled one (several pixels).
  constexpr double ERROR_THRESHOLD = 1.5;

  std::cout << "\nReprojection error per view:" << std::endl;
  std::vector<std::vector<cv::Point3f>> good_3d;
  std::vector<std::vector<cv::Point2f>> good_2d;
  for (std::size_t i = 0; i < view_errors.size(); i++) {
    const bool good = view_errors[i] <= ERROR_THRESHOLD;
    std::cout << "  [" << (i + 1) << "] " << view_errors[i] << " px"
              << (good ? "" : "   <-- discarded") << std::endl;
    if (good) {
      good_3d.push_back(chess_board_3d[i]);
      good_2d.push_back(chess_board_2d[i]);
    }
  }

  // ========================================
  // Calibrate again without the bad views
  // ========================================
  // When a calibration gives a high error, the reflex is to capture MORE
  // images. It is usually more effective to do the opposite: look at the
  // error per view and REMOVE the ones that stand out.
  // The poses (rvecs, tvecs) belong to the first calibration, so the axes
  // drawn on each view below use that calibration too
  const cv::Matx33f K_all = K;
  const cv::Vec<float, 5> dist_all = dist_coeffs;
  int views_used = static_cast<int>(view_errors.size());
  const std::size_t discarded = view_errors.size() - good_3d.size();
  if (discarded > 0 && good_3d.size() >= 3) {
    cv::Matx33f K_clean(cv::Matx33f::eye());
    cv::Vec<float, 5> dist_clean(0, 0, 0, 0, 0);
    std::vector<cv::Mat> rvecs_clean, tvecs_clean;
    const double error_clean = cv::calibrateCamera(
      good_3d, good_2d, frame_size, K_clean, dist_clean,
      rvecs_clean, tvecs_clean, flags);

    std::cout << "\nDiscarding " << discarded << " of " << view_errors.size()
              << " views above " << ERROR_THRESHOLD << " px:" << std::endl;
    std::cout << "  reprojection error " << error << " -> " << error_clean
              << " px" << std::endl;
    std::cout << "  fx " << K(0, 0) << " -> " << K_clean(0, 0) << std::endl;

    // Keep the better calibration for everything that follows
    K = K_clean;
    dist_coeffs = dist_clean;
    error = error_clean;
    views_used = static_cast<int>(good_3d.size());
  }

  // ========================================
  // Save the calibration
  // ========================================
  // The result of a calibration is worth nothing if it is not stored: pose
  // estimation (14_02) reads this kind of file for the camera it works with.
  // cv::FileStorage writes the YAML format that OpenCV reads back with the
  // same class.
  cv::FileStorage fs(out_path, cv::FileStorage::WRITE);
  fs << "image_width" << frame_size.width << "image_height" << frame_size.height;
  fs << "square_size_mm" << square_size.width;
  fs << "views_used" << views_used;
  fs << "reprojection_error" << error;
  fs << "camera_matrix" << cv::Mat(K);
  fs << "distortion_coefficients" << cv::Mat(dist_coeffs);
  fs.release();
  std::cout << "\nCalibration written to " << out_path << std::endl;

  // Method 1: cv::undistort() -- convenient but slow for video.
  // Internally it recomputes the full correction maps
  // (initUndistortRectifyMap + remap) on EVERY call, which is wasteful
  // when the calibration does not change between frames.
  cv::Mat first_img = cv::imread(calibrated_files[0], cv::IMREAD_COLOR);
  auto t_start = std::chrono::high_resolution_clock::now();
  cv::undistort(first_img, undistorted, K, dist_coeffs);
  auto t_end = std::chrono::high_resolution_clock::now();
  double undistort_ms =
    std::chrono::duration<double, std::milli>(t_end - t_start).count();
  std::cout << "undistort time: " << undistort_ms << " ms" << std::endl;

  // Display
  compareImages("Distortion corrected with undistort()", first_img, undistorted);

  // For real-time applications, we can use the remap method
  // Precompute lens correction interpolation
  cv::Mat map_x, map_y;
  cv::initUndistortRectifyMap(
    K,                  // Camera intrinsic matrix (3x3)
    dist_coeffs,        // Distortion coefficients (radial & tangential)
    cv::Matx33f::eye(), // Rectification matrix (identity if no rectification)
    K,                  // New intrinsic matrix after undistortion (can be modified)
    frame_size,         // Size of the output image (width, height)
    CV_32FC1,           // Type of the output maps (CV_32FC1 or CV_16SC2)
    map_x,              // Output map for x-coordinates
    map_y               // Output map for y-coordinates
  );

  // Show lens corrected images (only for images where the pattern was found)
  double total_remap_ms = 0.0;
  for (std::size_t i = 0; i < calibrated_files.size(); i++) {
    std::cout << "[" << (i + 1) << "/" << calibrated_files.size() << "] "
              << std::string(calibrated_files[i]) << std::endl;

    original = cv::imread(calibrated_files[i], cv::IMREAD_COLOR);

    // Draw the 3D axes
    cv::drawFrameAxes(original, K_all, dist_all, rvecs[i], tvecs[i], 120, 10);

    // Remap the image using the precomputed interpolation maps
    auto t_remap_start = std::chrono::high_resolution_clock::now();
    cv::remap(
      original,         // Input distorted image
      undistorted,      // Output undistorted image
      map_x,            // Precomputed x-coordinates map
      map_y,            // Precomputed y-coordinates map
      cv::INTER_LINEAR  // Interpolation method
    );
    auto t_remap_end = std::chrono::high_resolution_clock::now();
    double remap_ms =
      std::chrono::duration<double, std::milli>(t_remap_end - t_remap_start).count();
    total_remap_ms += remap_ms;

    // Display
    compareImages("Distortion corrected with remap()", original, undistorted);
  }

  std::cout << "Average remap time: "
            << total_remap_ms / calibrated_files.size() << " ms" << std::endl;

  return EXIT_SUCCESS;
}
