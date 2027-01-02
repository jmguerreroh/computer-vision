/**
 * @file main.cpp
 * @brief Contour detection and drawing using OpenCV findContours function
 * @author José Miguel Guerrero Hernández
 * @note This example demonstrates how to detect contours in a binary image
 *       using Canny edge detection and findContours, then draw them
 */

#include <string>
#include <algorithm>
#include <cstdlib>
#include <vector>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>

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

void showFit(const std::string & window, const cv::Mat & image)
{
  cv::imshow(window, fitToScreen(image));
}
}  // namespace

namespace Config
{
// Preprocessing parameters
constexpr int GAUSSIAN_KERNEL_SIZE = 5;
constexpr double GAUSSIAN_SIGMA = 0.0;

// Edge detection parameters
constexpr double CANNY_THRESHOLD_LOW = 50.0;
constexpr double CANNY_THRESHOLD_HIGH = 100.0;
constexpr int CANNY_APERTURE_SIZE = 3;

// Visualization parameters
constexpr int CONTOUR_THICKNESS = 2;
}

int main(int argc, char ** argv)
{
  // ========================================
  // Load Input Image
  // ========================================
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/coins.png | Input file}");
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
  cv::Mat gray, blurred;
  cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);

  // Apply Gaussian blur to reduce noise
  cv::GaussianBlur(gray, blurred,
                   cv::Size(Config::GAUSSIAN_KERNEL_SIZE, Config::GAUSSIAN_KERNEL_SIZE),
                   Config::GAUSSIAN_SIGMA);

  // ========================================
  // Edge Detection
  // ========================================
  cv::Mat edges;
  cv::Canny(blurred, edges,
            Config::CANNY_THRESHOLD_LOW,
            Config::CANNY_THRESHOLD_HIGH,
            Config::CANNY_APERTURE_SIZE);

  // ========================================
  // Contour Detection
  // ========================================
  // cv::findContours finds contours in a binary image
  // - RETR_TREE: Retrieves full hierarchy (all relationships)
  //   Alternatives: RETR_EXTERNAL (outermost only), RETR_LIST (no hierarchy)
  // - CHAIN_APPROX_SIMPLE: Stores only endpoints of segments
  //   Alternative: CHAIN_APPROX_NONE (all boundary points)
  // - hierarchy[i] = [next, previous, first_child, parent]
  std::vector<std::vector<cv::Point>> contours;
  std::vector<cv::Vec4i> hierarchy;
  cv::findContours(edges, contours, hierarchy, cv::RETR_TREE, cv::CHAIN_APPROX_SIMPLE);

  // Why so many contours? findContours traces the boundary of every WHITE
  // region. A Canny edge is itself a thin white stroke: a closed stroke
  // produces TWO nested contours (its outer and inner boundary), and an open
  // one a single contour that goes around it on both sides. The
  // alternative used in the next example -- binarizing with a threshold instead
  // of Canny -- yields exactly one contour per object.
  std::cout << "Total contours found: " << contours.size() << "\n" << std::endl;

  // ========================================
  // Visualization: Draw Contours
  // ========================================
  // Create black image for drawing contours
  cv::Mat contours_only = cv::Mat::zeros(edges.size(), CV_8UC3);

  // cv::drawContours draws detected contours
  // Parameters:
  // - contourIdx: -1 draws all contours
  // - maxLevel: how many levels of the hierarchy are drawn, the outermost
  //   contours being the first one. 1 would only draw the outline of each coin;
  //   data/coins.png has 5, the deepest being those of the relief. (With
  //   contourIdx = -1, recent versions of OpenCV draw them all anyway)
  cv::drawContours(contours_only, contours, -1, cv::Scalar(0, 0, 255),
                   Config::CONTOUR_THICKNESS, cv::LINE_8, hierarchy, 5);

  // Draw contours overlaid on original image
  cv::Mat contours_overlay = src.clone();
  cv::drawContours(contours_overlay, contours, -1, cv::Scalar(0, 255, 0),
                   Config::CONTOUR_THICKNESS, cv::LINE_8, hierarchy, 5);

  // ========================================
  // Display Results
  // ========================================
  showFit("Original Image", src);
  showFit("Grayscale", gray);
  showFit("Gaussian Blur", blurred);
  showFit("Canny Edges", edges);
  showFit("Contours Only", contours_only);
  showFit("Contours Overlay", contours_overlay);

  std::cout << "Press any key to exit..." << std::endl;
  cv::waitKey(0);
  cv::destroyAllWindows();

  return EXIT_SUCCESS;
}
