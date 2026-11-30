/**
 * @file main.cpp
 * @brief Compound morphological operations with cv::morphologyEx - sample code
 * @author José Miguel Guerrero Hernández
 * @note This program walks through the five compound operations that
 *       cv::morphologyEx offers, all built from erosion and dilation:
 *       opening, closing, morphological gradient, top-hat and black-hat.
 *       Opening removes small bright details, closing fills small dark holes,
 *       the gradient keeps the object outline and top-hat / black-hat keep
 *       the small bright / dark details.
 */

#include <string>
#include <algorithm>
#include <cstdlib>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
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

// Configuration constants
namespace Config
{
constexpr int MAX_OPERATOR = 4;   // 5 operations: open/close/gradient/tophat/blackhat
constexpr int MAX_ELEM = 2;
constexpr int MAX_KERNEL_SIZE = 21;
const char * WINDOW_NAME = "Compound Morphological Operations Demo";
const char * TRACKBAR_OPERATOR = "Op: 0 Open, 1 Close, 2 Gradient, 3 TopHat, 4 BlackHat";
const char * TRACKBAR_ELEMENT = "Element: 0: Rect - 1: Cross - 2: Ellipse";
const char * TRACKBAR_KERNEL = "Kernel size: 2n +1";
}

/**
 * @brief Application state for morphological operations
 */
struct MorphApp
{
  cv::Mat src;   // Source image
  cv::Mat dst;   // Destination image
};

// Global app state (required for OpenCV callbacks)
MorphApp app;

/**
 * @brief Callback function for trackbar events - applies the selected operation
 *
 * @note The two parameters are imposed by the OpenCV trackbar callback
 *       signature and are deliberately left unnamed: there is nothing to
 *       document about them, and the state comes from the global app object.
 *
 * Morphological transformations available (cv::MORPH_ERODE and
 * cv::MORPH_DILATE also exist, but are 11_01):
 *   cv::MORPH_OPEN     - Opening: erosion followed by dilation (removes noise)
 *   cv::MORPH_CLOSE    - Closing: dilation followed by erosion (fills holes)
 *   cv::MORPH_GRADIENT - Difference between dilation and erosion (edge detection)
 *   cv::MORPH_TOPHAT   - Difference between original and opened image (bright regions)
 *   cv::MORPH_BLACKHAT - Difference between closed and original image (dark regions)
 */
void morphologicalOperations(int, void *)
{
  // Get current trackbar positions
  int morph_operator = cv::getTrackbarPos(Config::TRACKBAR_OPERATOR, Config::WINDOW_NAME);
  int morph_elem = cv::getTrackbarPos(Config::TRACKBAR_ELEMENT, Config::WINDOW_NAME);
  int morph_size = cv::getTrackbarPos(Config::TRACKBAR_KERNEL, Config::WINDOW_NAME);

  // Map the trackbar position to the shape with the named constants, in the
  // order the trackbar label lists them
  static const int SHAPES[] = {cv::MORPH_RECT, cv::MORPH_CROSS, cv::MORPH_ELLIPSE};
  // Create the structuring element with specified shape and size
  cv::Mat element = cv::getStructuringElement(
        SHAPES[morph_elem],
        cv::Size(2 * morph_size + 1, 2 * morph_size + 1),
        cv::Point(morph_size, morph_size));

  // Map the trackbar position to the operation using the named constants
  // (never rely on the numeric values of an enum: they are an
  // implementation detail and make the code unreadable)
  static const int OPERATIONS[] = {
    cv::MORPH_OPEN,      // 0: erosion then dilation - removes small bright spots
    cv::MORPH_CLOSE,     // 1: dilation then erosion - fills small dark holes
    cv::MORPH_GRADIENT,  // 2: dilation minus erosion - object outlines
    cv::MORPH_TOPHAT,    // 3: original minus opening - small BRIGHT details
    cv::MORPH_BLACKHAT   // 4: closing minus original - small DARK details
  };
  const int operation = OPERATIONS[morph_operator];

  // On a colour image every operation is applied to each channel separately.
  // Top-hat and black-hat isolate details smaller than the structuring
  // element, the basis of grey-level morphology for illumination correction
  // (11_07)
  cv::morphologyEx(app.src, app.dst, operation, element);

  showFit(Config::WINDOW_NAME, app.dst);
}

int main(int argc, char ** argv)
{
  // Parse command line arguments
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/horse.png | Input file}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  app.src = cv::imread(
    cv::samples::findFile(parser.get<std::string>("@input"), false), cv::IMREAD_COLOR);

  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  if (app.src.empty()) {
    std::cout << "Could not open or find the image!\n" << std::endl;
    std::cout << "Usage: " << argv[0] << " <Input image>" << std::endl;
    return EXIT_FAILURE;
  }

  // Create the display window
  cv::namedWindow(Config::WINDOW_NAME, cv::WINDOW_AUTOSIZE);

  // Create trackbars for interactive control
  cv::createTrackbar(Config::TRACKBAR_OPERATOR, Config::WINDOW_NAME,
    nullptr, Config::MAX_OPERATOR, morphologicalOperations);
  cv::createTrackbar(Config::TRACKBAR_ELEMENT, Config::WINDOW_NAME,
    nullptr, Config::MAX_ELEM, morphologicalOperations);
  cv::createTrackbar(Config::TRACKBAR_KERNEL, Config::WINDOW_NAME,
    nullptr, Config::MAX_KERNEL_SIZE, morphologicalOperations);

  // Set initial kernel size to 1
  cv::setTrackbarPos(Config::TRACKBAR_KERNEL, Config::WINDOW_NAME, 1);

  // Apply initial operation
  morphologicalOperations(0, nullptr);

  cv::waitKey(0);

  return EXIT_SUCCESS;
}
