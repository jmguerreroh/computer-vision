/**
 * @file main.cpp
 * @brief Gabor filter bank for oriented texture analysis
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - How to build Gabor kernels with cv::getGaborKernel()
 * - Applying a bank of filters at several orientations with filter2D (detailed in 04_02)
 * - Visualizing each kernel next to its filter response
 *
 * A Gabor filter is a sinusoid modulated by a Gaussian envelope. It responds
 * strongly where the image contains a specific FREQUENCY at a specific
 * ORIENTATION, which is why banks of Gabor filters are a classic tool for
 * texture description (and a good model of the receptive fields found in the
 * human visual cortex).
 *
 * @note This filter belongs to the transform-domain family of 06_01..06_03
 *       (it selects frequency content), and that is where the book places it,
 *       but in practice it is applied by SPATIAL convolution. The single call
 *       it needs, cv::filter2D, is used here as a black box and taken apart
 *       in 04_02, kernel by kernel.
 */

#include <string>
#include <algorithm>
#include <cstdlib>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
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
}  // namespace

// Gabor kernel parameters (see comments in main for their meaning)
namespace Config
{
constexpr int KERNEL_SIZE = 31;      // Kernel width/height in pixels (odd)
constexpr double SIGMA = 4.0;        // Std-dev of the Gaussian envelope
constexpr double LAMBDA = 10.0;      // Wavelength of the sinusoid (px/cycle)
constexpr double GAMMA = 0.5;        // Spatial aspect ratio (<1 = elongated)
constexpr double PSI = 0.0;          // Phase offset of the sinusoid
constexpr int NUM_ORIENTATIONS = 4;  // Bank size: 0, 45, 90, 135 degrees
}

int main(int argc, char ** argv)
{
  // Load image in grayscale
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
  cv::Mat src = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_GRAYSCALE);

  if (src.empty()) {
    std::cerr << "Error: Could not load image '" << image_path << "'" << std::endl;
    return EXIT_FAILURE;
  }

  // Work in float [0,1], as in 04_02 (precise filtering, easy display)
  src.convertTo(src, CV_32F, 1.0 / 255.0);

  std::cout << "=== Gabor Filter Bank ===" << std::endl;
  std::cout << "Kernel: " << Config::KERNEL_SIZE << "x" << Config::KERNEL_SIZE
            << "  sigma=" << Config::SIGMA
            << "  lambda=" << Config::LAMBDA
            << "  gamma=" << Config::GAMMA << std::endl;
  std::cout << "Orientations: " << Config::NUM_ORIENTATIONS
            << " (0, 45, 90, 135 degrees, clockwise)" << std::endl;

  showFit("Original", src);

  // The responses are kept and shown at the end, once the largest of all of
  // them is known: with the same scale, their brightness can be compared
  std::vector<cv::Mat> responses;
  double largest = 1e-6;  // not zero, or a flat image would divide by it

  // Build and apply one Gabor filter per orientation
  //
  // cv::getGaborKernel(ksize, sigma, theta, lambda, gamma, psi)
  //   sigma:  width of the Gaussian envelope -- how far the filter "sees"
  //   theta:  orientation of the sinusoid normal; the filter responds to
  //           edges/stripes PERPENDICULAR to this angle
  //   lambda: wavelength -- the stripe spacing the filter is tuned to
  //   gamma:  aspect ratio of the envelope (1 = circular, <1 = elongated
  //           along the stripes, making orientation selectivity sharper)
  //   psi:    phase (0 = even/cosine filter, pi/2 = odd/sine filter)
  for (int i = 0; i < Config::NUM_ORIENTATIONS; ++i) {
    const double theta = i * CV_PI / Config::NUM_ORIENTATIONS;
    const int degrees = i * 180 / Config::NUM_ORIENTATIONS;

    cv::Mat kernel = cv::getGaborKernel(
      cv::Size(Config::KERNEL_SIZE, Config::KERNEL_SIZE),
      Config::SIGMA, theta, Config::LAMBDA, Config::GAMMA, Config::PSI, CV_32F);

    // With psi = 0 the kernel does not add up to zero, so it would also answer
    // to a flat area. Without its mean, only the stripes are left. Dividing by
    // the sum of the absolute values keeps the response within [-1, 1]
    kernel -= cv::mean(kernel)[0];
    kernel /= cv::norm(kernel, cv::NORM_L1);

    // Same spatial convolution (correlation) taken apart in 04_02
    cv::Mat response;
    cv::filter2D(src, response, CV_32F, kernel);
    responses.push_back(response);
    largest = std::max(largest, cv::norm(response, cv::NORM_INF));

    // --- Visualization ---
    // Kernel: tiny (31x31), so upscale with INTER_NEAREST to see its shape;
    // normalize because its values are centered around zero
    cv::Mat kernel_display;
    cv::normalize(kernel, kernel_display, 0, 1, cv::NORM_MINMAX);
    cv::resize(kernel_display, kernel_display, cv::Size(128, 128), 0, 0,
               cv::INTER_NEAREST);
    showFit("Kernel " + std::to_string(degrees) + " deg", kernel_display);

    std::cout << "  theta = " << degrees
              << " deg -> responds to structures oriented at "
              << (degrees + 90) % 180 << " deg" << std::endl;
  }

  // Responses: bright or dark where the image matches the orientation of the
  // filter, and mid-gray where it does not answer (they are signed, as in the
  // Sobel display of 04_02). The largest response of the bank fills the range
  for (int i = 0; i < Config::NUM_ORIENTATIONS; ++i) {
    cv::Mat response_display;
    responses[i].convertTo(response_display, CV_32F, 0.5 / largest, 0.5);
    showFit("Response " + std::to_string(i * 180 / Config::NUM_ORIENTATIONS) + " deg",
            response_display);
  }

  std::cout << "\nObserve how each response highlights only the edges" << std::endl;
  std::cout << "aligned with its filter (e.g. the 0 deg filter answers to" << std::endl;
  std::cout << "vertical structures). A texture descriptor is built by" << std::endl;
  std::cout << "collecting the response energy of every filter in the bank." << std::endl;
  std::cout << "\nPress any key to exit..." << std::endl;
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
