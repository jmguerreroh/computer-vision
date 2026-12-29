/**
 * @file main.cpp
 * @brief Image thresholding comparison: fixed vs Otsu vs adaptive methods
 * @author José Miguel Guerrero Hernández
 *
 * @note Thresholding converts grayscale images to binary images.
 *          This example compares different thresholding methods:
 *
 *          Fixed threshold methods (require manual threshold selection):
 *            - THRESH_BINARY:     pixel > thresh ? maxval : 0
 *            - THRESH_BINARY_INV: pixel > thresh ? 0 : maxval
 *            - THRESH_TRUNC:      pixel > thresh ? thresh : pixel
 *            - THRESH_TOZERO:     pixel > thresh ? pixel : 0
 *            - THRESH_TOZERO_INV: pixel > thresh ? 0 : pixel
 *
 *          Automatic threshold methods:
 *            - THRESH_OTSU: Calculates optimal threshold by minimizing
 *              intra-class variance (assumes bimodal histogram)
 *            - THRESH_TRIANGLE: Uses triangle algorithm (good for
 *              unimodal histograms with a tail)
 *            - Ridler-Calvard: not in OpenCV, so it is programmed here. It
 *              alternates between splitting the pixels with a threshold and
 *              moving that threshold to the midpoint of the two means
 *
 *          Note: THRESH_OTSU and THRESH_TRIANGLE are flags that can be
 *          combined with THRESH_BINARY or THRESH_BINARY_INV using OR (|).
 *          The threshold value passed is ignored; the computed value is returned.
 *
 *          Adaptive threshold (local method):
 *            - Unlike all methods above, which use ONE global threshold,
 *              cv::adaptiveThreshold computes a DIFFERENT threshold for each
 *              pixel from its local neighborhood. This is the tool of choice
 *              when illumination is not uniform across the image.
 */

#include <cmath>
#include <cstdlib>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <vector>
#include <iostream>

namespace
{
// The comparison grid puts five panels side by side. It is wider than the
// windows of the other examples: at 800 px each panel would be unreadable. Only
// the panels sent to the screen are reduced, once and with INTER_AREA, which is
// the interpolation meant for shrinking: the thresholds always work on the
// full-resolution image
constexpr int MAX_GRID_WIDTH = 1600;
constexpr int GRID_COLUMNS = 5;

// Reduces a result to the size of a panel of the grid and writes its caption.
// The caption goes on the reduced panel: drawn at full resolution it would
// shrink with the image and stop being readable
cv::Mat makePanel(const cv::Mat & image, const std::string & text)
{
  cv::Mat panel = image.clone();
  const double factor = static_cast<double>(MAX_GRID_WIDTH) / (GRID_COLUMNS * image.cols);
  if (factor < 1.0) {
    cv::resize(image, panel, cv::Size(), factor, factor, cv::INTER_AREA);
  }
  if (panel.channels() == 1) {
    cv::cvtColor(panel, panel, cv::COLOR_GRAY2BGR);  // for the colored text
  }
  cv::putText(panel, text, cv::Point(10, 25), cv::FONT_HERSHEY_SIMPLEX,
              0.6, cv::Scalar(0, 255, 0), 2);
  return panel;
}

/**
 * @brief Threshold of Ridler and Calvard, also called isodata
 *
 * Starts from the mean of the image, splits the levels into two classes with
 * it, and takes as the next threshold the midpoint between the means of the two
 * classes, until it stops moving. It works on the histogram and not on the
 * pixels, so each iteration costs 256 sums whatever the size of the image
 *
 * @param gray Source grayscale image
 * @param epsilon The iteration stops when the threshold moves less than this
 * @return Every threshold visited, from the mean of the image to the final one
 */
std::vector<double> ridlerCalvard(const cv::Mat & gray, double epsilon)
{
  cv::Mat histogram;
  const int channels[] = {0};
  const int bins[] = {256};
  const float range[] = {0, 256};
  const float * ranges[] = {range};
  cv::calcHist(&gray, 1, channels, cv::Mat(), histogram, 1, bins, ranges);

  std::vector<double> thresholds{cv::mean(gray)[0]};
  const int MAX_ITERATIONS = 100;
  for (int i = 0; i < MAX_ITERATIONS; ++i) {
    // Pixels and sum of levels of each class: 0 up to the threshold, 1 above it
    double pixels[2] = {0, 0};
    double sum[2] = {0, 0};
    for (int level = 0; level < 256; ++level) {
      const double count = histogram.at<float>(level);
      const int side = level > thresholds.back() ? 1 : 0;
      pixels[side] += count;
      sum[side] += count * level;
    }
    if (pixels[0] == 0 || pixels[1] == 0) {
      break;  // a class is empty (a flat image): there is nothing to separate
    }
    const double next = 0.5 * (sum[0] / pixels[0] + sum[1] / pixels[1]);
    const double step = std::abs(next - thresholds.back());
    thresholds.push_back(next);
    if (step < epsilon) {
      break;
    }
  }
  return thresholds;
}
}  // namespace

/**
 * @brief Applies a threshold and builds its panel, labeled with the threshold value
 * @param src Source grayscale image
 * @param thresh Threshold value (ignored for OTSU/TRIANGLE)
 * @param type Threshold type flag
 * @param label Text label to display
 * @return Panel of the comparison grid, already reduced
 */
cv::Mat applyThreshold(const cv::Mat & src, double thresh, int type, const std::string & label)
{
  cv::Mat dst;
  double computed = cv::threshold(src, dst, thresh, 255, type);

  // Method name and threshold value
  // Cast to int for cleaner display (e.g., "127" instead of "127.000000")
  return makePanel(dst, label + " (T=" + std::to_string(static_cast<int>(computed)) + ")");
}

int main(int argc, char ** argv)
{
  // Load input image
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
  cv::Mat src = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_COLOR);

  if (src.empty()) {
    std::cerr << "Error: Could not open or find the image!" << std::endl;
    std::cerr << "Path: " << image_path << std::endl;
    std::cerr << "Usage: " << argv[0] << " <Input image>" << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // Preprocessing
  // ========================================

  // Thresholding works on a single channel.
  // The gray image is decoded as such, like the figures of the book do. Reading
  // it in color and converting with cv::cvtColor rounds differently (about
  // 800 000 pixels of coins.png change by one level), and that is enough to
  // move Otsu's threshold from 171 to 172, so the output would not match the
  // book
  const cv::Mat gray = cv::imread(cv::samples::findFile(image_path, false),
                                  cv::IMREAD_GRAYSCALE);

  // ========================================
  // Apply Different Thresholding Methods
  // ========================================

  // Fixed threshold value for manual methods
  const int FIXED_THRESH = 127;

  // Apply different thresholding methods
  // Fixed threshold methods (all use the same threshold value: 127)
  cv::Mat binary = applyThreshold(gray, FIXED_THRESH, cv::THRESH_BINARY, "BINARY");
  cv::Mat binary_inv = applyThreshold(gray, FIXED_THRESH, cv::THRESH_BINARY_INV, "BINARY_INV");
  cv::Mat trunc = applyThreshold(gray, FIXED_THRESH, cv::THRESH_TRUNC, "TRUNC");
  cv::Mat to_zero = applyThreshold(gray, FIXED_THRESH, cv::THRESH_TOZERO, "TOZERO");
  cv::Mat to_zero_inv = applyThreshold(gray, FIXED_THRESH, cv::THRESH_TOZERO_INV, "TOZERO_INV");

  // Automatic threshold methods (threshold value is computed automatically)
  // OTSU: Best for bimodal histograms (two distinct peaks)
  cv::Mat otsu = applyThreshold(gray, 0, cv::THRESH_BINARY | cv::THRESH_OTSU, "OTSU");

  // TRIANGLE: Best for unimodal histograms with tail
  cv::Mat triangle = applyThreshold(gray, 0, cv::THRESH_BINARY | cv::THRESH_TRIANGLE, "TRIANGLE");

  // RIDLER: Ridler-Calvard, programmed in ridlerCalvard()
  const std::vector<double> visited = ridlerCalvard(gray, 0.05);
  cv::Mat ridler = applyThreshold(gray, visited.back(), cv::THRESH_BINARY, "RIDLER");

  // Both methods look for the threshold that best separates two classes, so
  // they are compared: value by value and on the binary image that comes out
  cv::Mat otsu_binary, ridler_binary;
  const double otsu_value =
    cv::threshold(gray, otsu_binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
  cv::threshold(gray, ridler_binary, visited.back(), 255, cv::THRESH_BINARY);
  const int different = cv::countNonZero(otsu_binary != ridler_binary);

  std::cout << cv::format("Ridler-Calvard, from the mean: %.2f", visited.front());
  for (size_t i = 1; i < visited.size(); ++i) {
    std::cout << cv::format(" -> %.2f", visited[i]);
  }
  std::cout << std::endl;
  std::cout << cv::format("Otsu: %.0f, Ridler-Calvard: %.2f, pixels that change: %d",
                          otsu_value, visited.back(), different) << std::endl;

  // ADAPTIVE: local threshold, one value per pixel
  //
  // cv::adaptiveThreshold(src, dst, maxValue, adaptiveMethod, thresholdType,
  //                       blockSize, C)
  //   adaptiveMethod: how the local threshold is computed
  //     * ADAPTIVE_THRESH_MEAN_C:     mean of the blockSize x blockSize window
  //     * ADAPTIVE_THRESH_GAUSSIAN_C: Gaussian-weighted mean (smoother)
  //   blockSize: neighborhood size (odd, e.g. 11)
  //   C: constant subtracted from the local mean (fine-tunes sensitivity)
  //
  // With uneven illumination a global threshold loses entire regions to
  // black or white; the adaptive method keeps local structures everywhere.
  cv::Mat adaptive_raw;
  cv::adaptiveThreshold(gray, adaptive_raw, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C,
                        cv::THRESH_BINARY, 11, 2);
  const cv::Mat adaptive = makePanel(adaptive_raw, "ADAPTIVE (local)");

  // ========================================
  // Visualization: Create Comparison Grid
  // ========================================

  // Create labeled original image for grid
  const cv::Mat original = makePanel(src, "ORIGINAL");

  // Create comparison grid using hconcat/vconcat
  // hconcat: horizontal concatenation (places images side by side in a row)
  // vconcat: vertical concatenation (stacks rows on top of each other)
  // Row 1: Original | Binary  | Binary_Inv | Otsu     | Triangle
  // Row 2: Trunc    | ToZero  | ToZero_Inv | Ridler   | Adaptive
  // Ridler goes right below Otsu, to compare them at a glance
  cv::Mat row1, row2, comparison;
  cv::hconcat(std::vector<cv::Mat>{original, binary, binary_inv, otsu, triangle}, row1);
  cv::hconcat(std::vector<cv::Mat>{trunc, to_zero, to_zero_inv, ridler, adaptive}, row2);
  cv::vconcat(row1, row2, comparison);

  // Display results
  cv::imshow("Threshold Methods Comparison (global + adaptive)", comparison);
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
