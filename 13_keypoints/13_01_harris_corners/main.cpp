/**
 * @file main.cpp
 * @brief Harris corner detector with interactive threshold control
 * @author José Miguel Guerrero Hernández
 * @note This example demonstrates Harris corner detection algorithm with
 *       a trackbar to adjust the corner response threshold in real-time
 * @see https://docs.opencv.org/4.x/d4/d7d/tutorial_harris_detector.html
 */

#include <algorithm>
#include <cstdlib>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <string>

namespace
{
// The images this example works on are about 1400 px on the long side, and
// several windows at that size do not fit on a normal screen. The processing
// always runs at full resolution: only the copy sent to the screen is reduced,
// with INTER_AREA, which is the interpolation meant for shrinking
constexpr int MAX_DISPLAY_SIDE = 800;

// Returns the copy that goes to the screen, already reduced. Whatever is drawn
// on the result keeps its size in screen pixels, so labels are written here and
// not on the full-resolution frame: drawn before the reduction they shrink with
// it and stop being readable
cv::Mat fitToScreen(const cv::Mat & image)
{
  const int side = std::max(image.cols, image.rows);
  if (side <= MAX_DISPLAY_SIDE || image.empty()) {
    return image.clone();
  }
  const double factor = static_cast<double>(MAX_DISPLAY_SIDE) / side;
  cv::Mat reduced;
  cv::resize(image, reduced, cv::Size(), factor, factor, cv::INTER_AREA);
  return reduced;
}

// Text drawn on the full-resolution image shrinks with the on-screen reduction.
// Raising the font by the same factor makes it land at the size it was written
// for. Labels anchored to a region cannot simply be drawn after the reduction,
// because their position comes from the coordinates of the full-size image
double fontFor(const cv::Mat & image, double base)
{
  const int side = std::max(image.cols, image.rows);
  return side <= MAX_DISPLAY_SIDE ? base : base * side / MAX_DISPLAY_SIDE;
}

void showFit(const std::string & window, const cv::Mat & image)
{
  cv::imshow(window, fitToScreen(image));
}
}  // namespace

namespace Config
{
// Harris corner detection parameters
// Window over which the structure tensor is summed (the derivatives use APERTURE_SIZE)
constexpr int BLOCK_SIZE = 2;
constexpr int APERTURE_SIZE = 3;          // Sobel operator aperture size (3, 5, or 7)
constexpr double K_VALUE = 0.04;          // Harris free parameter (typical: 0.04-0.06)

// Visualization parameters
constexpr int CORNER_RADIUS_RESPONSE = 4;
constexpr int CORNER_RADIUS_ORIGINAL = 5;
constexpr int CORNER_CENTER_RADIUS = 2;
constexpr int CIRCLE_THICKNESS = 2;
constexpr double TEXT_FONT_SCALE = 0.7;
constexpr int TEXT_THICKNESS = 2;
constexpr int TEXT_Y_OFFSET = 25;
constexpr int TEXT_X_MARGIN = 10;

// Trackbar parameters
constexpr int MAX_THRESHOLD = 255;
constexpr int DEFAULT_THRESHOLD = 120;
}

/**
 * @brief Structure to hold image data for trackbar callback
 */
struct HarrisData
{
  cv::Mat src;
  cv::Mat src_gray;
};

/**
 * @brief Callback function for Harris corner detection with adjustable threshold
 * @param thresh Threshold value from trackbar
 * @param userdata Pointer to HarrisData structure
 *
 * Harris corner detector algorithm:
 * 1. Compute image derivatives (Sobel)
 * 2. Construct structure tensor M from products of derivatives
 * 3. Compute corner response: R = det(M) - k·trace(M)²
 * 4. Threshold response to identify corners
 */
void cornerHarris_callback(int thresh, void * userdata)
{
  HarrisData * data = static_cast<HarrisData *>(userdata);

  // ========================================
  // Compute Corner Response
  // ========================================
  // cv::cornerHarris computes Harris corner response for each pixel
  // Output is a float matrix where higher values indicate stronger corners
  cv::Mat corner_response;
  cv::cornerHarris(data->src_gray, corner_response,
                   Config::BLOCK_SIZE, Config::APERTURE_SIZE, Config::K_VALUE);

  // ========================================
  // Normalize and Prepare for Visualization
  // ========================================
  // Normalize corner response to 0-255 range
  cv::Mat response_norm;
  cv::normalize(corner_response, response_norm, 0, 255, cv::NORM_MINMAX, CV_32FC1);

  // Convert to 8-bit for display
  cv::Mat response_scaled;
  cv::convertScaleAbs(response_norm, response_scaled);

  // ========================================
  // Detect and Visualize Corners
  // ========================================
  cv::Mat corners_on_response = response_scaled.clone();
  cv::Mat corners_on_original = data->src.clone();

  int pixel_count = 0;

  // Mark every pixel above the threshold. There is no non-maximum suppression,
  // so each corner gives a group of pixels and the count is not one of corners
  for (int y = 0; y < response_norm.rows; ++y) {
    for (int x = 0; x < response_norm.cols; ++x) {
      if (static_cast<int>(response_norm.at<float>(y, x)) > thresh) {
        const cv::Point corner(x, y);

        // Draw on response map (black circles)
        cv::circle(corners_on_response, corner,
                  Config::CORNER_RADIUS_RESPONSE, cv::Scalar(0),
                  Config::CIRCLE_THICKNESS);

        // Draw on original image (green circles with red center)
        cv::circle(corners_on_original, corner,
                  Config::CORNER_RADIUS_ORIGINAL, cv::Scalar(0, 255, 0),
                  Config::CIRCLE_THICKNESS);
        cv::circle(corners_on_original, corner,
                  Config::CORNER_CENTER_RADIUS, cv::Scalar(0, 0, 255),
                  cv::FILLED);

        ++pixel_count;
      }
    }
  }

  // ========================================
  // Display Information and Results
  // ========================================
  const std::string info = "Pixels above threshold: " + std::to_string(pixel_count) +
    " | Threshold: " + std::to_string(thresh);
  cv::putText(corners_on_original, info,
              cv::Point(Config::TEXT_X_MARGIN, Config::TEXT_Y_OFFSET),
              cv::FONT_HERSHEY_SIMPLEX, fontFor(corners_on_original, Config::TEXT_FONT_SCALE),
              cv::Scalar(0, 0, 255), Config::TEXT_THICKNESS);

  // Show results
  showFit("Corner Response Map", response_scaled);
  showFit("Detected Corners (on Response)", corners_on_response);
  showFit("Detected Corners (on Original)", corners_on_original);
}

int main(int argc, char ** argv)
{
  // ========================================
  // Load Input Image
  // ========================================
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/chess.png | Input file}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string image_path = parser.get<std::string>("@input");

  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  const cv::Mat src = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_COLOR);

  if (src.empty()) {
    std::cerr << "Error: Could not open or find the image!" << std::endl;
    std::cerr << "Path: " << image_path << std::endl;
    std::cerr << "Usage: " << argv[0] << " <Input image>" << std::endl;
    return EXIT_FAILURE;
  }

  std::cout << "Image loaded: " << src.cols << "x" << src.rows << " pixels\n" << std::endl;

  // ========================================
  // Preprocessing
  // ========================================
  // Convert to grayscale (Harris detector requires single-channel image)
  cv::Mat src_gray;
  cv::cvtColor(src, src_gray, cv::COLOR_BGR2GRAY);

  // Prepare data for callback
  HarrisData harris_data{src, src_gray};

  // ========================================
  // Interactive GUI Setup
  // ========================================
  const std::string control_window = "Harris Corner Detector - Controls";
  const std::string trackbar_name = "Threshold";

  cv::namedWindow(control_window);

  // Create trackbar for threshold adjustment
  // Moving the slider automatically calls cornerHarris_callback
  cv::createTrackbar(trackbar_name, control_window, nullptr,
                     Config::MAX_THRESHOLD, cornerHarris_callback, &harris_data);
  cv::setTrackbarPos(trackbar_name, control_window, Config::DEFAULT_THRESHOLD);

  // Show instructions in control window
  cv::Mat control_display = src.clone();
  cv::putText(control_display, "Adjust threshold to detect corners",
              cv::Point(Config::TEXT_X_MARGIN, 30),
              cv::FONT_HERSHEY_SIMPLEX, fontFor(control_display, Config::TEXT_FONT_SCALE),
              cv::Scalar(0, 0, 255), Config::TEXT_THICKNESS);
  showFit(control_window, control_display);

  // ========================================
  // Execute Initial Detection
  // ========================================
  cornerHarris_callback(Config::DEFAULT_THRESHOLD, &harris_data);

  // ========================================
  // Display Instructions and Wait
  // ========================================
  std::cout << "========================================" << std::endl;
  std::cout << "Harris Corner Detector" << std::endl;
  std::cout << "========================================" << std::endl;
  std::cout << "Parameters:" << std::endl;
  std::cout << "  Block size: " << Config::BLOCK_SIZE << std::endl;
  std::cout << "  Aperture size: " << Config::APERTURE_SIZE << std::endl;
  std::cout << "  K value: " << Config::K_VALUE << std::endl;
  std::cout << "========================================" << std::endl;
  std::cout << "Instructions:" << std::endl;
  std::cout << "  Adjust the threshold slider to control" << std::endl;
  std::cout << "  corner sensitivity:" << std::endl;
  std::cout << "  - Higher threshold → fewer, stronger corners" << std::endl;
  std::cout << "  - Lower threshold → more corners (may include noise)" << std::endl;
  std::cout << "========================================" << std::endl;
  std::cout << "Press any key to exit..." << std::endl;

  cv::waitKey(0);
  cv::destroyAllWindows();

  return EXIT_SUCCESS;
}
