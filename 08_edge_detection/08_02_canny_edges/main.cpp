/**
 * @file main.cpp
 * @brief Canny edge detection demonstration using OpenCV
 * @author José Miguel Guerrero Hernández
 * @note The Canny algorithm is a multi-stage edge detector that uses:
 *       1) Gaussian filter for noise reduction (NOT done by cv::Canny: the
 *          caller smooths first, which is what the second version below does)
 *       2) Gradient calculation using Sobel operators
 *       3) Non-maximum suppression for edge thinning
 *       4) Hysteresis thresholding for edge tracking
 */

#include <string>
#include <algorithm>
#include <cstdlib>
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

int main(int argc, char ** argv)
{
  // Load input image in color
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/building_facade.png | Input file}");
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
  cv::Mat image = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_COLOR);

  if (image.empty()) {
    std::cerr << "Error: Could not open or find the image!" << std::endl;
    std::cerr << "Path: " << image_path << std::endl;
    std::cerr << "Usage: " << argv[0] << " <Input image>" << std::endl;
    return EXIT_FAILURE;
  }

  // Convert to grayscale (Canny requires single-channel image)
  cv::Mat gray;
  cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

  // ========================================
  // Canny edge detection - Version 1: Direct on grayscale
  // ========================================
  cv::Mat edges_direct;

  // cv::Canny(input, output, lowThreshold, highThreshold, apertureSize, L2gradient)
  // Parameters:
  //   input: 8-bit single-channel (grayscale) image
  //   output: binary edge map (0 or 255)
  //   lowThreshold: lower bound for hysteresis (50)
  //   highThreshold: upper bound for hysteresis (150)
  //     Recommended ratio: high/low = 2:1 or 3:1 (here 3:1)
  //   apertureSize: Sobel operator kernel size (3, 5, or 7)
  //   L2gradient: if true, uses more accurate L2 norm (sqrt(Gx² + Gy²))
  //
  // Hysteresis thresholding:
  //   Gradient > highThreshold → strong edge (always kept)
  //   Gradient < lowThreshold → discarded (not an edge)
  //   Gradient between thresholds → weak edge (kept only if connected to strong edge)
  cv::Canny(gray, edges_direct, 50, 150, 3, false);

  // ========================================
  // Canny edge detection - Version 2: With explicit Gaussian blur preprocessing
  // ========================================
  // cv::Canny does not smooth the image itself (its only filtering is the
  // Sobel aperture), so the Gaussian stage of the algorithm is up to the caller
  cv::Mat blurred, edges_blurred;
  cv::GaussianBlur(gray, blurred, cv::Size(5, 5), 1.4);
  cv::Canny(blurred, edges_blurred, 50, 150, 3, false);

  // Display results
  showFit("1. Original (Color)", image);
  showFit("2. Grayscale", gray);
  showFit("3. Canny Edges (Direct)", edges_direct);
  showFit("4. Blurred", blurred);
  showFit("5. Canny Edges (After Blur)", edges_blurred);

  // Wait for user input and exit
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
