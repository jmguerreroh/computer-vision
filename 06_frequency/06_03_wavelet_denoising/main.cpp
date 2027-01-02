/**
 * @file main.cpp
 * @brief Haar wavelet transform for image and real-time video denoising
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - 2D Haar Wavelet Transform (DWT) implementation
 * - Multi-resolution analysis with configurable iterations
 * - Wavelet coefficient shrinkage methods for denoising:
 *   - Hard shrinkage: threshold small coefficients to zero
 *   - Soft shrinkage: threshold and reduce magnitude
 *   - Garrot shrinkage: non-linear shrinkage function
 * - Measuring with the PSNR what the denoising gains, against a Gaussian blur
 *
 * Haar Wavelet Decomposition, laid out as in the book:
 * - Approximation (LL = PB/PB): low-pass in both directions (top-left)
 * - Horizontal detail (LH = PB/PA): horizontal edges (top-right)
 * - Vertical detail (HL = PA/PB): vertical edges (bottom-left)
 * - Diagonal detail (HH = PA/PA): diagonal edges (bottom-right)
 * The first letter is the filter along x and the second the filter along y.
 *
 * Mathematical basis (orthonormal Haar, block p00..p11):
 * - Forward:  LL = (p00 + p01 + p10 + p11) / 2, and the details are signed
 *             half-sums of the same four pixels
 * - Inverse:  the same four combinations, with the same factor 1/2
 *
 * That 1/2 is the 1/sqrt(2) of each axis, twice. An orthonormal transform keeps
 * the energy: Gaussian noise of a given sigma in the image is noise of the same
 * sigma in the coefficients, so the threshold can be chosen from it.
 *
 * With an image, the example adds synthetic noise to it, removes it and
 * compares the result with the clean image. --camera denoises the live video.
 */

#include <algorithm>
#include <cstdlib>
#include <string>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/videoio.hpp>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace
{
// Wavelet denoising
constexpr int NUM_LEVELS = 3;         // Decomposition levels
constexpr float THRESHOLD = 30.0f;    // Shrinkage threshold, 1.5 times the sigma of the noise

// Synthetic noise added to the image, with a fixed seed: reproducible runs
constexpr double NOISE_SIGMA = 20.0;
constexpr int NOISE_SEED = 42;

// The images this example works on are about 1400 px on the long side, and
// several windows at that size do not fit on a normal screen. The processing
// always runs at full resolution: only the copy sent to the screen is reduced,
// with INTER_AREA, which is the interpolation meant for shrinking
constexpr int MAX_DISPLAY_SIDE = 800;

void showFit(const std::string & window, const cv::Mat & image)
{
  const int side = std::max(image.cols, image.rows);
  if (side <= MAX_DISPLAY_SIDE) {
    cv::imshow(window, image);
    return;
  }
  const double factor = static_cast<double>(MAX_DISPLAY_SIDE) / side;
  cv::Mat reduced;
  cv::resize(image, reduced, cv::Size(), factor, factor, cv::INTER_AREA);
  cv::imshow(window, reduced);
}
}  // namespace

/**
 * @brief Enumeration of wavelet coefficient shrinkage methods
 *
 * Shrinkage is used to denoise images by reducing small coefficients
 * that are likely to be noise rather than signal.
 */
enum ShrinkageType
{
  SHRINK_NONE   = 0,    ///< No filtering applied
  SHRINK_HARD   = 1,    ///< Hard shrinkage: zero if |d| <= T, else keep d
  SHRINK_SOFT   = 2,    ///< Soft shrinkage: zero if |d| <= T, else sgn(d)*(|d|-T)
  SHRINK_GARROT = 3     ///< Garrot shrinkage: zero if |d| <= T, else d - T²/d
};

/**
 * @brief Displays usage information
 * @param argv Command line arguments
 */
void printHelp(char ** argv)
{
  std::cout << "\n"
            << "Haar Wavelet Transform Demo\n"
            << "===========================\n"
            << "This program applies Haar wavelet transform for image denoising.\n\n"
            << "Usage: " << argv[0] << " [options]\n"
            << "  No arguments: Add noise to building_facade.png and remove it\n"
            << "  <image_path>: The same with another image\n"
            << "  --camera:     Denoise the default camera, in real time\n\n"
            << "Controls (video mode):\n"
            << "  SPACE - Save current frame\n"
            << "  Q/ESC - Quit\n\n";
}

/**
 * @brief Signum function
 * @param x Input value
 * @return -1 if x < 0, 0 if x == 0, 1 if x > 0
 */
float sgn(float x)
{
  if (x > 0.0f) {return 1.0f;}
  if (x < 0.0f) {return -1.0f;}
  return 0.0f;
}

/**
 * @brief Soft shrinkage function
 *
 * Reduces magnitude by threshold T, zeros values below T.
 * Provides smoother results than hard shrinkage.
 *
 * @param d Wavelet coefficient value
 * @param T Threshold value
 * @return Shrunk coefficient: sgn(d) * max(|d| - T, 0)
 */
float softShrink(float d, float T)
{
  float abs_d = std::fabs(d);
  if (abs_d > T) {
    return sgn(d) * (abs_d - T);
  }
  return 0.0f;
}

/**
 * @brief Hard shrinkage function
 *
 * Keeps coefficients above threshold unchanged, zeros the rest.
 * Simple but can introduce artifacts at threshold boundary.
 *
 * @param d Wavelet coefficient value
 * @param T Threshold value
 * @return Original value if |d| > T, else 0
 */
float hardShrink(float d, float T)
{
  if (std::fabs(d) > T) {
    return d;
  }
  return 0.0f;
}

/**
 * @brief Garrot (non-negative garrote) shrinkage function
 *
 * Non-linear shrinkage that provides a compromise between
 * hard and soft shrinkage. Better preserves large coefficients.
 *
 * @param d Wavelet coefficient value
 * @param T Threshold value
 * @return Shrunk coefficient: d - T²/d if |d| > T, else 0
 */
float garrotShrink(float d, float T)
{
  if (std::fabs(d) > T) {
    return d - (T * T) / d;
  }
  return 0.0f;
}

/**
 * @brief Pad image to make dimensions divisible by 2^nIterations
 * @param src Source image
 * @param nIterations Number of wavelet decomposition levels
 * @return Padded image with appropriate dimensions
 */
static cv::Mat padForWavelet(const cv::Mat & src, int nIterations)
{
  int divisor = 1 << nIterations;  // 2^nIterations

  // Calculate required dimensions (must be divisible by divisor)
  int new_cols = ((src.cols + divisor - 1) / divisor) * divisor;
  int new_rows = ((src.rows + divisor - 1) / divisor) * divisor;

  if (new_cols == src.cols && new_rows == src.rows) {
    return src.clone();
  }

  // Pad image to required dimensions
  cv::Mat padded;
  cv::copyMakeBorder(src, padded, 0, new_rows - src.rows,
                     0, new_cols - src.cols,
                     cv::BORDER_REPLICATE);

  std::cout << "Padded from " << src.cols << "x" << src.rows
            << " to " << padded.cols << "x" << padded.rows
            << " (divisible by " << divisor << ")" << std::endl;

  return padded;
}

/**
 * @brief Perform 2D Haar Wavelet Transform (forward DWT)
 *
 * Decomposes the image into four sub-bands at each level:
 * - LL (Approximation): twice the average of the 2x2 block - top-left quadrant
 * - LH (Horizontal detail): Horizontal edge info - top-right quadrant
 * - HL (Vertical detail): Vertical edge info - bottom-left quadrant
 * - HH (Diagonal detail): Diagonal edge info - bottom-right quadrant
 *
 * Layout after transform (NIter=1):
 * +-------+-------+
 * |  LL   |  LH   |
 * | (c)   | (dh)  |
 * +-------+-------+
 * |  HL   |  HH   |
 * | (dv)  | (dd)  |
 * +-------+-------+
 *
 * @param src Source matrix (CV_32FC1), modified during processing
 * @param dst Destination matrix (CV_32FC1) for wavelet coefficients
 * @param nIterations Number of decomposition levels
 */
static void haarWaveletTransform(cv::Mat & src, cv::Mat & dst, int nIterations)
{
  // CV_Assert stays active in release builds (plain assert() is compiled
  // out with -O2/NDEBUG, silently removing the type check)
  CV_Assert(src.type() == CV_32FC1);
  CV_Assert(dst.type() == CV_32FC1);

  int width = src.cols;
  int height = src.rows;

  for (int k = 0; k < nIterations; k++) {
    // Current sub-band dimensions (halved at each level)
    int half_width = width >> (k + 1);
    int half_height = height >> (k + 1);

    for (int y = 0; y < half_height; y++) {
      for (int x = 0; x < half_width; x++) {
        // Get 2x2 block of pixels
        float p00 = src.at<float>(2 * y, 2 * x);                  // top-left
        float p01 = src.at<float>(2 * y, 2 * x + 1);              // top-right
        float p10 = src.at<float>(2 * y + 1, 2 * x);              // bottom-left
        float p11 = src.at<float>(2 * y + 1, 2 * x + 1);          // bottom-right

        // Approximation (LL): 2x the average of the four pixels
        float c = (p00 + p01 + p10 + p11) * 0.5f;
        dst.at<float>(y, x) = c;

        // Horizontal detail (LH): difference between rows
        float dh = (p00 + p01 - p10 - p11) * 0.5f;
        dst.at<float>(y, x + half_width) = dh;

        // Vertical detail (HL): difference between columns
        float dv = (p00 - p01 + p10 - p11) * 0.5f;
        dst.at<float>(y + half_height, x) = dv;

        // Diagonal detail (HH): diagonal difference
        float dd = (p00 - p01 - p10 + p11) * 0.5f;
        dst.at<float>(y + half_height, x + half_width) = dd;
      }
    }
    // Copy result for next iteration (operates on LL quadrant)
    dst.copyTo(src);
  }
}

/**
 * @brief Perform Inverse 2D Haar Wavelet Transform (IDWT) with shrinkage
 *
 * Reconstructs the image from wavelet coefficients while optionally
 * applying shrinkage to detail coefficients for denoising.
 *
 * The shrinkage is applied only to detail coefficients (LH, HL, HH),
 * not to the approximation (LL), as noise primarily affects high-frequency
 * components.
 *
 * @param src Source matrix with wavelet coefficients (modified)
 * @param dst Destination matrix for reconstructed image
 * @param nIterations Number of decomposition levels to reconstruct
 * @param shrinkageType Type of shrinkage filter (SHRINK_NONE, SHRINK_HARD, etc.)
 * @param threshold Shrinkage threshold value
 */
static void inverseHaarWavelet(
  cv::Mat & src, cv::Mat & dst, int nIterations,
  ShrinkageType shrinkageType = SHRINK_NONE,
  float threshold = 50.0f)
{
  CV_Assert(src.type() == CV_32FC1);
  CV_Assert(dst.type() == CV_32FC1);

  int width = src.cols;
  int height = src.rows;

  // Reconstruct from coarsest to finest level
  for (int k = nIterations; k > 0; k--) {
    int half_width = width >> k;
    int half_height = height >> k;

    for (int y = 0; y < half_height; y++) {
      for (int x = 0; x < half_width; x++) {
        // Extract coefficients from the four quadrants
        float c = src.at<float>(y, x);                                 // LL (approximation)
        float dh = src.at<float>(y, x + half_width);                   // LH (horizontal detail)
        float dv = src.at<float>(y + half_height, x);                  // HL (vertical detail)
        float dd = src.at<float>(y + half_height, x + half_width);     // HH (diagonal detail)

        // Apply shrinkage to detail coefficients for denoising
        switch (shrinkageType) {
          case SHRINK_HARD:
            dh = hardShrink(dh, threshold);
            dv = hardShrink(dv, threshold);
            dd = hardShrink(dd, threshold);
            break;
          case SHRINK_SOFT:
            dh = softShrink(dh, threshold);
            dv = softShrink(dv, threshold);
            dd = softShrink(dd, threshold);
            break;
          case SHRINK_GARROT:
            dh = garrotShrink(dh, threshold);
            dv = garrotShrink(dv, threshold);
            dd = garrotShrink(dd, threshold);
            break;
          case SHRINK_NONE:
          default:
            // No shrinkage applied
            break;
        }

        // Reconstruct 2x2 block from coefficients
        dst.at<float>(y * 2, x * 2) = 0.5f * (c + dh + dv + dd);
        dst.at<float>(y * 2, x * 2 + 1) = 0.5f * (c + dh - dv - dd);
        dst.at<float>(y * 2 + 1, x * 2) = 0.5f * (c - dh + dv - dd);
        dst.at<float>(y * 2 + 1, x * 2 + 1) = 0.5f * (c - dh - dv + dd);
      }
    }

    // Copy reconstructed region for next level
    int reconstructed_width = width >> (k - 1);
    int reconstructed_height = height >> (k - 1);
    cv::Mat src_region = src(cv::Rect(0, 0, reconstructed_width, reconstructed_height));
    cv::Mat dst_region = dst(cv::Rect(0, 0, reconstructed_width, reconstructed_height));
    dst_region.copyTo(src_region);
  }
}

/**
 * @brief Normalize matrix values to [0, 1] range for visualization
 * @param mat Input/output matrix to normalize
 */
void normalizeForDisplay(cv::Mat & mat)
{
  double min_val, max_val;
  cv::minMaxLoc(mat, &min_val, &max_val);

  if ((max_val - min_val) > 0) {
    mat = (mat - min_val) / (max_val - min_val);
  }
}

/**
 * @brief Scales the coefficients to [0, 1] for visualization
 *
 * The approximation of n levels reaches 255 * 2^n and the details are much
 * smaller: with a single scale for all of them they would not be seen. The
 * approximation gets its own range, and the details are drawn around mid-gray,
 * which is zero.
 *
 * @param coeffs Wavelet coefficients (CV_32FC1)
 * @param nIterations Number of decomposition levels
 * @return Image in [0, 1]
 */
cv::Mat coefficientsForDisplay(const cv::Mat & coeffs, int nIterations)
{
  constexpr double DETAIL_RANGE = 100.0;  // A detail of +-100 reaches white or black
  cv::Mat display;
  coeffs.convertTo(display, CV_32F, 0.5 / DETAIL_RANGE, 0.5);

  const int levels = 1 << nIterations;
  const cv::Rect approximation(0, 0, coeffs.cols / levels, coeffs.rows / levels);
  cv::Mat(coeffs(approximation) / (255.0 * levels)).copyTo(display(approximation));
  return display;
}

/**
 * @brief Adds noise to an image, removes it with the Haar wavelet and measures it
 * @param image_path Path to the input image
 * @return EXIT_SUCCESS, or EXIT_FAILURE if the image cannot be read
 */
int processImage(const std::string & image_path)
{
  std::cout << "=== Haar Wavelet Image Denoising ===" << std::endl;
  std::cout << "Image: " << image_path << std::endl;
  std::cout << "Decomposition levels: " << NUM_LEVELS << std::endl;
  std::cout << "Shrinkage type: Garrot" << std::endl;
  std::cout << "Threshold: " << THRESHOLD << std::endl;

  // Load image
  cv::Mat image = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_GRAYSCALE);
  if (image.empty()) {
    std::cerr << "Error: Could not load image '" << image_path << "'" << std::endl;
    return EXIT_FAILURE;
  }

  std::cout << "Original size: " << image.cols << "x" << image.rows << " pixels" << std::endl;

  // Add Gaussian noise. The sum is done in float and rounded back to 8 bits,
  // as a camera would deliver it
  cv::Mat noise(image.size(), CV_32FC1), noisy;
  cv::RNG rng(NOISE_SEED);
  rng.fill(noise, cv::RNG::NORMAL, 0.0, NOISE_SIGMA);
  cv::add(image, noise, noisy, cv::noArray(), CV_8U);

  // Pad the image if necessary and convert it to float
  cv::Mat src_float;
  padForWavelet(noisy, NUM_LEVELS).convertTo(src_float, CV_32FC1);

  // Allocate working matrices
  cv::Mat wavelet_coeffs = cv::Mat::zeros(src_float.size(), CV_32FC1);
  cv::Mat temp_coeffs;
  cv::Mat filtered_result(src_float.size(), CV_32FC1);

  // Forward transform, and inverse transform with denoising. The inverse
  // modifies its input, so it works on a copy of the coefficients
  haarWaveletTransform(src_float, wavelet_coeffs, NUM_LEVELS);
  wavelet_coeffs.copyTo(temp_coeffs);
  inverseHaarWavelet(temp_coeffs, filtered_result, NUM_LEVELS, SHRINK_GARROT, THRESHOLD);

  // Back to 8 bits, without the padding
  cv::Mat denoised, blurred;
  filtered_result(cv::Rect(cv::Point(0, 0), image.size())).convertTo(denoised, CV_8U);

  // The reference to beat: a Gaussian blur averages the noise away as well,
  // but it blurs the edges with it
  cv::GaussianBlur(noisy, blurred, cv::Size(5, 5), 0);

  std::cout << "\nPSNR against the clean image (higher is better):" << std::endl;
  std::cout << "  noisy (sigma " << NOISE_SIGMA << "): " << cv::PSNR(image, noisy) << " dB"
            << std::endl;
  std::cout << "  wavelet:          " << cv::PSNR(image, denoised) << " dB" << std::endl;
  std::cout << "  Gaussian 5x5:     " << cv::PSNR(image, blurred) << " dB" << std::endl;

  // Display results
  showFit("Original Image", image);
  showFit("Noisy Image", noisy);
  showFit("Wavelet Coefficients", coefficientsForDisplay(wavelet_coeffs, NUM_LEVELS));
  showFit("Denoised Image", denoised);
  showFit("Gaussian 5x5", blurred);

  std::cout << "\nPress any key to exit..." << std::endl;
  cv::waitKey(0);

  return EXIT_SUCCESS;
}

/**
 * @brief Process video stream with Haar wavelet denoising
 *
 * Displays three windows:
 * 1. Original video frame
 * 2. Wavelet coefficients (multi-resolution decomposition)
 * 3. Filtered/denoised result
 *
 * @param capture OpenCV video capture object
 * @return 0 on success
 */
int processVideo(cv::VideoCapture & capture)
{
  int frame_count = 0;

  std::cout << "=== Haar Wavelet Video Denoising ===" << std::endl;
  std::cout << "Decomposition levels: " << NUM_LEVELS << std::endl;
  std::cout << "Shrinkage type: Garrot" << std::endl;
  std::cout << "Threshold: " << THRESHOLD << std::endl;
  std::cout << "\nControls:" << std::endl;
  std::cout << "  SPACE - Save current frame" << std::endl;
  std::cout << "  Q/ESC - Quit" << std::endl;

  // Create resizable windows
  cv::namedWindow("Original", cv::WINDOW_KEEPRATIO);
  cv::namedWindow("Wavelet Coefficients", cv::WINDOW_KEEPRATIO);
  cv::namedWindow("Denoised", cv::WINDOW_KEEPRATIO);

  // Read first frame to get dimensions
  cv::Mat frame;
  capture >> frame;
  if (frame.empty()) {
    std::cerr << "Error: Could not read frame from camera" << std::endl;
    return EXIT_FAILURE;
  }

  // Determine required dimensions for wavelet transform
  int divisor = 1 << NUM_LEVELS;  // 2^NUM_LEVELS
  int required_cols = ((frame.cols + divisor - 1) / divisor) * divisor;
  int required_rows = ((frame.rows + divisor - 1) / divisor) * divisor;

  if (required_cols != frame.cols || required_rows != frame.rows) {
    std::cout << "Note: Frames will be padded from " << frame.cols << "x" << frame.rows
              << " to " << required_cols << "x" << required_rows << std::endl;
  }

  // Allocate working matrices with required dimensions
  cv::Mat gray_frame(required_rows, required_cols, CV_8UC1);
  cv::Mat src_float(required_rows, required_cols, CV_32FC1);
  cv::Mat wavelet_coeffs(required_rows, required_cols, CV_32FC1);
  cv::Mat temp_coeffs(required_rows, required_cols, CV_32FC1);
  cv::Mat filtered_result(required_rows, required_cols, CV_32FC1);

  // Main processing loop
  while (true) {
    // Capture frame
    capture >> frame;
    if (frame.empty()) {
      std::cerr << "Error: The camera stopped delivering frames" << std::endl;
      return EXIT_FAILURE;
    }

    // Convert to grayscale
    cv::Mat gray_temp;
    cv::cvtColor(frame, gray_temp, cv::COLOR_BGR2GRAY);

    // Pad if necessary
    if (gray_temp.cols != gray_frame.cols || gray_temp.rows != gray_frame.rows) {
      cv::copyMakeBorder(gray_temp, gray_frame, 0, gray_frame.rows - gray_temp.rows,
                         0, gray_frame.cols - gray_temp.cols,
                         cv::BORDER_REPLICATE);
    } else {
      gray_frame = gray_temp;
    }

    // Convert to float format
    gray_frame.convertTo(src_float, CV_32FC1);

    // Initialize output and perform forward wavelet transform
    wavelet_coeffs = 0;
    haarWaveletTransform(src_float, wavelet_coeffs, NUM_LEVELS);

    // Copy coefficients for inverse transform
    wavelet_coeffs.copyTo(temp_coeffs);

    // Perform inverse transform with denoising
    inverseHaarWavelet(temp_coeffs, filtered_result, NUM_LEVELS,
                           SHRINK_GARROT, THRESHOLD);

    // Display original frame
    cv::imshow("Original", frame);

    // Display the wavelet coefficients
    cv::imshow("Wavelet Coefficients", coefficientsForDisplay(wavelet_coeffs, NUM_LEVELS));

    // Display normalized filtered result
    cv::Mat filtered_display = filtered_result.clone();
    normalizeForDisplay(filtered_display);
    cv::imshow("Denoised", filtered_display);

    // Handle keyboard input
    char key = static_cast<char>(cv::waitKey(5));
    switch (key) {
      case 'q':
      case 'Q':
      case 27:  // ESC key
        return EXIT_SUCCESS;

      case ' ': // Save frame
        {
          std::ostringstream oss;
          oss << "frame_" << std::setfill('0') << std::setw(3) << frame_count++ << ".jpg";
          // It returns false if it cannot write, as in a read-only folder
          if (cv::imwrite(oss.str(), frame)) {
            std::cout << "Saved: " << oss.str() << std::endl;
          } else {
            std::cerr << "Error: could not write " << oss.str() << std::endl;
          }
        }
        break;

      default:
        break;
    }
  }

  return EXIT_SUCCESS;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{camera | | Denoise the default camera instead of an image}"
    "{@input | ../../data/building_facade.png | Image file}");
  if (parser.has("help")) {
    parser.printMessage();
    printHelp(argv);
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
  if (!parser.has("camera")) {
    return processImage(image_path);
  }

  // Otherwise, use the camera for real-time processing
  cv::VideoCapture capture(0);

  if (!capture.isOpened()) {
    std::cerr << "Error: Could not open camera" << std::endl;
    std::cerr << "Make sure a camera is connected and accessible" << std::endl;
    return EXIT_FAILURE;
  }

  return processVideo(capture);
}
