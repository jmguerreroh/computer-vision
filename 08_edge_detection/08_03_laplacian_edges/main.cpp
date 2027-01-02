/**
 * @file main.cpp
 * @brief Laplacian edge detection using manual masks and OpenCV's Laplacian function
 * @author José Miguel Guerrero Hernández
 * @note The Laplacian is a second-order derivative operator that detects edges
 *       by finding areas of rapid intensity change. It is isotropic
 *       (rotation invariant), exactly so only in the continuous operator:
 *       a 3x3 mask is for turns of 90 degrees. It detects edges in all
 *       directions at once.
 *
 *       Next to an edge the response has two lobes, one of each sign, and the
 *       edge is where it changes sign. The last part of the example looks for
 *       those zero crossings and turns the response into a map of edges
 */

#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <vector>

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

// Value that a given percentage of the absolute responses does not exceed
double percentileOfMagnitude(const cv::Mat & response, double percent)
{
  std::vector<float> values;
  cv::Mat(cv::abs(response)).reshape(1, 1).copyTo(values);
  const size_t position = static_cast<size_t>(percent / 100.0 * (values.size() - 1));
  std::nth_element(values.begin(), values.begin() + position, values.end());
  return values[position];
}

/**
 * @brief Marks the zero crossings of a signed Laplacian
 *
 * A pixel is an edge if its value is below -threshold and that of some neighbor
 * above +threshold, or the other way around. Asking for both sides is what
 * tells an edge from noise, which swings around zero without going far from it
 *
 * @param laplacian Response with sign (CV_32F)
 * @param threshold Contrast demanded on each side
 * @param window Side of the square where the opposite sign is looked for
 */
cv::Mat zeroCrossings(const cv::Mat & laplacian, double threshold, int window)
{
  cv::Mat edges = cv::Mat::zeros(laplacian.size(), CV_8U);
  const cv::Rect image(cv::Point(0, 0), laplacian.size());
  const int radius = window / 2;
  for (int y = 0; y < laplacian.rows; ++y) {
    for (int x = 0; x < laplacian.cols; ++x) {
      const float value = laplacian.at<float>(y, x);
      if (std::abs(value) <= threshold) {
        continue;  // no contrast on this side: most of the pixels stop here
      }
      // The window, without the part that falls outside the image
      const cv::Rect around =
        cv::Rect(x - radius, y - radius, window, window) & image;
      double lowest, highest;
      cv::minMaxLoc(laplacian(around), &lowest, &highest);
      if (value < 0 ? highest > threshold : lowest < -threshold) {
        edges.at<uchar>(y, x) = 255;
      }
    }
  }
  return edges;
}

// Laplacian of the image, smoothed first if sigma is not zero, zero crossings
// and one line with the result
cv::Mat findEdges(const cv::Mat & gray, double sigma, int window)
{
  // The sign is what matters here, so the image goes to float: neither the
  // smoothing nor the derivative lose decimals or negative values
  cv::Mat image, laplacian;
  gray.convertTo(image, CV_32F);
  if (sigma > 0) {
    cv::GaussianBlur(image, image, cv::Size(), sigma);
  }
  cv::Laplacian(image, laplacian, CV_32F, 1);

  // Smoothing shrinks the response, so a fixed threshold would not be
  // comparable between the two cases. The percentile adapts to each of them
  const double threshold = percentileOfMagnitude(laplacian, 95.0);
  const cv::Mat edges = zeroCrossings(laplacian, threshold, window);
  std::cout << cv::format("Zero crossings, sigma = %.0f, window %dx%d: t = %.1f, "
                          "%.2f %% of the pixels", sigma, window, window, threshold,
                          100.0 * cv::countNonZero(edges) / edges.total()) << std::endl;
  return edges;
}
}  // namespace

int main(int argc, char ** argv)
{
  // Load input image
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
  cv::Mat src = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_COLOR);

  if (src.empty()) {
    std::cerr << "Error: Could not open or find the image!" << std::endl;
    std::cerr << "Path: " << image_path << std::endl;
    std::cerr << "Usage: " << argv[0] << " <Input image>" << std::endl;
    return EXIT_FAILURE;
  }

  // Convert to grayscale for better edge detection
  cv::Mat gray;
  cv::cvtColor(src, gray, cv::COLOR_BGR2GRAY);

  // ========================================
  // Method 1: Manual Laplacian masks with filter2D
  // ========================================

  // Define Laplacian kernels (second-order derivative approximation)
  // Note: Kernels with center +4/-4 (or +8/-8) differ only in sign. After applying
  //       abs(), both produce identical results, so we show different connectivity instead.

  // 4-connected Laplacian kernel (considers only horizontal/vertical neighbors)
  cv::Mat kernel_4connected = (cv::Mat_<char>(3, 3) <<
    0, -1, 0,
    -1, 4, -1,
    0, -1, 0);

  // 8-connected Laplacian kernel (considers all 8 neighbors) - more sensitive
  cv::Mat kernel_8connected = (cv::Mat_<char>(3, 3) <<
    -1, -1, -1,
    -1, 8, -1,
    -1, -1, -1);

  // Apply the Laplacian masks
  // filter2D(src, dst, ddepth, kernel) - correlates the image with the kernel,
  // the same as a convolution because these masks are symmetric
  // Note: CV_16S (16-bit signed) is used to properly handle negative values
  //       from the second derivative. Using CV_8U would clip negatives to 0.
  cv::Mat laplacian_4conn, laplacian_8conn;
  cv::filter2D(gray, laplacian_4conn, CV_16S, kernel_4connected);
  cv::filter2D(gray, laplacian_8conn, CV_16S, kernel_8connected);

  // Convert to absolute values for display (8-bit unsigned)
  cv::Mat abs_laplacian_4conn, abs_laplacian_8conn;
  cv::convertScaleAbs(laplacian_4conn, abs_laplacian_4conn);
  cv::convertScaleAbs(laplacian_8conn, abs_laplacian_8conn);

  // Display manual mask results
  showFit("Original (Color)", src);
  showFit("Grayscale", gray);
  showFit("Manual: Laplacian 4-connected", abs_laplacian_4conn);
  showFit("Manual: Laplacian 8-connected", abs_laplacian_8conn);

  // ========================================
  // Method 2: OpenCV Laplacian function
  // ========================================

  // cv::Laplacian(src, dst, ddepth, ksize, scale, delta, borderType)
  // Parameters:
  //   src: input image (single-channel preferred)
  //   dst: output image (same size as input)
  //   ddepth: output image depth (CV_16S recommended to avoid overflow)
  //   ksize: aperture size for Sobel operator (1, 3, 5, or 7)
  //          ksize=1 uses a basic 3x3 kernel without Gaussian smoothing
  //          ksize>1 uses a more sophisticated calculation via Sobel operators
  cv::Mat laplacian_opencv;
  cv::Laplacian(gray, laplacian_opencv, CV_16S, 1);

  // Convert to absolute values for display
  cv::Mat abs_laplacian_opencv;
  cv::convertScaleAbs(laplacian_opencv, abs_laplacian_opencv);

  // Display OpenCV Laplacian result
  showFit("OpenCV: Laplacian (ksize=1)", abs_laplacian_opencv);

  // ========================================
  // Zero crossings: from the response to a map of edges
  // ========================================

  // The gray image is decoded as such, like the figures of the book do:
  // cv::cvtColor rounds differently and moves the percentages a little
  const cv::Mat gray_direct = cv::imread(cv::samples::findFile(image_path, false),
                                         cv::IMREAD_GRAYSCALE);

  showFit("Zero crossings", findEdges(gray_direct, 0.0, 3));

  // Smoothing before deriving is the Laplacian of Gaussian. It also moves the
  // two lobes apart, and a 3x3 window no longer reaches from one to the other:
  // the window has to grow with sigma
  findEdges(gray_direct, 1.0, 3);
  showFit("Zero crossings after smoothing (sigma = 1, 5x5)", findEdges(gray_direct, 1.0, 5));

  // Wait for user input and exit
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
