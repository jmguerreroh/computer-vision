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
 *            - Gaussian Bayes: not in OpenCV either. It fits a normal to each
 *              class of Otsu and cuts where the two curves cross, so it also
 *              takes into account how spread out each class is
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

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <vector>
#include <iostream>

namespace
{
// The comparison grid holds twelve panels, four by row. It is larger than the
// windows of the other examples: at 800 px each panel would be unreadable. Only
// the panels sent to the screen are reduced, once and with INTER_AREA, which is
// the interpolation meant for shrinking: the thresholds always work on the
// full-resolution image
constexpr int MAX_GRID_WIDTH = 1600;
constexpr int MAX_GRID_HEIGHT = 900;
constexpr int GRID_COLUMNS = 4;
constexpr int GRID_ROWS = 3;

// Writes the caption of a panel
void putCaption(cv::Mat & panel, const std::string & text)
{
  cv::putText(panel, text, cv::Point(10, 25), cv::FONT_HERSHEY_SIMPLEX,
              0.6, cv::Scalar(0, 255, 0), 2);
}

// Reduces a result to the size of a panel of the grid and writes its caption.
// The caption goes on the reduced panel: drawn at full resolution it would
// shrink with the image and stop being readable
cv::Mat makePanel(const cv::Mat & image, const std::string & text)
{
  cv::Mat panel = image.clone();
  const double factor = std::min(
    static_cast<double>(MAX_GRID_WIDTH) / (GRID_COLUMNS * image.cols),
    static_cast<double>(MAX_GRID_HEIGHT) / (GRID_ROWS * image.rows));
  if (factor < 1.0) {
    cv::resize(image, panel, cv::Size(), factor, factor, cv::INTER_AREA);
  }
  if (panel.channels() == 1) {
    cv::cvtColor(panel, panel, cv::COLOR_GRAY2BGR);  // for the colored text
  }
  putCaption(panel, text);
  return panel;
}

// Pixels of each of the 256 gray levels
cv::Mat grayHistogram(const cv::Mat & gray)
{
  cv::Mat histogram;
  const int channels[] = {0};
  const int bins[] = {256};
  const float range[] = {0, 256};
  const float * ranges[] = {range};
  cv::calcHist(&gray, 1, channels, cv::Mat(), histogram, 1, bins, ranges);
  return histogram;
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
  const cv::Mat histogram = grayHistogram(gray);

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

// One of the two classes of a histogram, modeled as a normal distribution
struct GaussianClass
{
  double weight = 0;    // P: share of the pixels that belong to the class
  double mean = 0;
  double variance = 0;

  // P * p(z): what the class contributes to the histogram at a level
  double at(double level) const
  {
    const double distance = level - mean;
    return weight * std::exp(-distance * distance / (2 * variance)) /
           std::sqrt(2 * CV_PI * variance);
  }
};

struct BayesFit
{
  GaussianClass dark, bright;     // classes 1 and 2 of the book
  std::vector<double> roots;      // levels where both contribute the same
  double threshold = -1;          // the root between the two means
  std::string problem;            // why there is no threshold; empty if there is
};

/**
 * @brief Threshold of the Gaussian Bayes classifier
 *
 * Splits the levels in two with an initial threshold, fits a normal to each
 * side and solves P1 * p1(T) = P2 * p2(T): the level where a pixel is as likely
 * to come from one class as from the other. Taking logarithms, that is the
 * quadratic equation A * T^2 + B * T + C = 0
 *
 * @param histogram 256 bins, as grayHistogram() returns it
 * @param split Initial threshold, that of Otsu: levels up to it are the dark class
 * @return The two classes, the roots and the threshold, or the reason why there is none
 */
BayesFit bayesThreshold(const cv::Mat & histogram, double split)
{
  BayesFit fit;
  const double total = cv::sum(histogram)[0];
  for (GaussianClass * side : {&fit.dark, &fit.bright}) {
    double pixels = 0, sum = 0, squares = 0;
    for (int level = 0; level < histogram.rows; ++level) {
      if ((level <= split) == (side == &fit.dark)) {
        const double count = histogram.at<float>(level);
        pixels += count;
        sum += count * level;
        squares += count * level * level;
      }
    }
    if (pixels > 0) {
      side->weight = pixels / total;
      side->mean = sum / pixels;
      side->variance = squares / pixels - side->mean * side->mean;
    }
  }
  const double w1 = fit.dark.weight, w2 = fit.bright.weight;
  const double m1 = fit.dark.mean, m2 = fit.bright.mean;
  const double v1 = fit.dark.variance, v2 = fit.bright.variance;
  if (w1 == 0 || w2 == 0) {
    fit.problem = "one of the two classes is empty";
    return fit;
  }
  const double NO_VARIANCE = 1e-6;    // above the rounding of the sums
  if (v1 < NO_VARIANCE || v2 < NO_VARIANCE) {
    fit.problem = "one of the two classes has a single level, so no normal fits it";
    return fit;
  }

  const double a = v1 - v2;
  const double b = 2 * (m1 * v2 - m2 * v1);
  const double c = v1 * m2 * m2 - v2 * m1 * m1 +
    2 * v1 * v2 * std::log(std::sqrt(v2) * w1 / (std::sqrt(v1) * w2));
  if (std::abs(a) < 1e-9 * (v1 + v2)) {
    fit.roots = {-c / b};             // equal variances: the equation is linear
  } else {
    const double discriminant = b * b - 4 * a * c;
    if (discriminant >= 0) {
      const double root = std::sqrt(discriminant);
      fit.roots = {(-b - root) / (2 * a), (-b + root) / (2 * a)};
      std::sort(fit.roots.begin(), fit.roots.end());
    }
  }

  // Between the means the balance only tips once from the dark class to the
  // bright one, so at most one of the roots falls there
  for (const double root : fit.roots) {
    if (root > m1 && root < m2) {
      fit.threshold = root;
      return fit;
    }
  }
  fit.problem = "the two normals do not cross between their means";
  return fit;
}

/**
 * @brief Panel with the histogram, the two normals of Bayes and the thresholds
 *
 * The vertical axis is logarithmic: in a linear one the peak of the background
 * of coins.png would flatten everything else. On that axis a normal is a
 * parabola, so the two roots are where two parabolas meet
 */
cv::Mat histogramPanel(
  const cv::Mat & histogram, const BayesFit & fit, double otsu, const cv::Size & size)
{
  const cv::Scalar OTSU_COLOR(0, 200, 255), BAYES_COLOR(255, 120, 255), CURVE_COLOR(255, 220, 0);
  cv::Mat panel(size, CV_8UC3, cv::Scalar::all(30));
  const int top = 60;                 // the three lines of text go above
  const double total = cv::sum(histogram)[0];
  double highest = 0;
  cv::minMaxLoc(histogram, nullptr, &highest);

  // Down to a tenth of a pixel, so that a level with one pixel is visible
  const double lowest = std::log(0.1);
  const auto x = [&](double level) {return cvRound((level + 0.5) * size.width / 256.0);};
  const auto y = [&](double pixels) {
      const double height = (std::log(std::max(pixels, 0.1)) - lowest) /
        (std::log(highest) - lowest);
      return cvRound(size.height - 1 - height * (size.height - 1 - top));
    };

  for (int level = 0; level < 256; ++level) {
    const float count = histogram.at<float>(level);
    if (count > 0) {
      cv::rectangle(panel, cv::Point(level * size.width / 256, y(count)),
                    cv::Point((level + 1) * size.width / 256 - 1, size.height - 1),
                    cv::Scalar::all(110), cv::FILLED);
    }
  }
  if (fit.dark.variance > 0 && fit.bright.variance > 0) {
    for (const GaussianClass & side : {fit.dark, fit.bright}) {
      for (int level = 1; level < 256; ++level) {
        const double from = total * side.at(level - 1), to = total * side.at(level);
        if (from > 0.1 || to > 0.1) {
          cv::line(panel, cv::Point(x(level - 1), y(from)), cv::Point(x(level), y(to)),
                   CURVE_COLOR, 1, cv::LINE_AA);
        }
      }
    }
  }
  cv::line(panel, cv::Point(x(otsu), top), cv::Point(x(otsu), size.height - 1), OTSU_COLOR, 2);
  cv::putText(panel, cv::format("Otsu %.0f", otsu), cv::Point(10, 45),
              cv::FONT_HERSHEY_SIMPLEX, 0.5, OTSU_COLOR, 1, cv::LINE_AA);
  if (fit.problem.empty()) {
    const int column = x(fit.threshold);
    cv::line(panel, cv::Point(column, top), cv::Point(column, size.height - 1), BAYES_COLOR, 2);
    cv::putText(panel, cv::format("Bayes %.1f", fit.threshold), cv::Point(110, 45),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, BAYES_COLOR, 1, cv::LINE_AA);
  }
  putCaption(panel, "HISTOGRAM (log)");
  return panel;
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

  // BAYES: Gaussian Bayes classifier, programmed in bayesThreshold(). It starts
  // from the two classes of Otsu
  const cv::Mat histogram = grayHistogram(gray);
  const BayesFit fit = bayesThreshold(histogram, otsu_value);
  std::cout << "Bayes, a normal for each class of Otsu:" << std::endl;
  std::cout << cv::format("  dark   (f <= %.0f): P = %.4f, mean = %6.2f, sigma = %5.2f",
                          otsu_value, fit.dark.weight, fit.dark.mean,
                          std::sqrt(std::max(fit.dark.variance, 0.0))) << std::endl;
  std::cout << cv::format("  bright (f >  %.0f): P = %.4f, mean = %6.2f, sigma = %5.2f",
                          otsu_value, fit.bright.weight, fit.bright.mean,
                          std::sqrt(std::max(fit.bright.variance, 0.0))) << std::endl;
  if (!fit.roots.empty()) {
    std::cout << cv::format("  roots: %.2f", fit.roots.front());
    if (fit.roots.size() == 2) {
      std::cout << cv::format(" and %.2f", fit.roots.back());
    }
    std::cout << std::endl;
  }
  cv::Mat bayes;
  if (fit.problem.empty()) {
    bayes = applyThreshold(gray, fit.threshold, cv::THRESH_BINARY, "BAYES");
    cv::Mat bayes_binary;
    cv::threshold(gray, bayes_binary, fit.threshold, 255, cv::THRESH_BINARY);
    const double pixels = static_cast<double>(gray.total());
    std::cout << cv::format("Otsu: %.0f, Bayes: %.2f, pixels that change: %d",
                            otsu_value, fit.threshold,
                            cv::countNonZero(otsu_binary != bayes_binary)) << std::endl;
    std::cout << cv::format("Dark part of the image: %.1f %% with Otsu, %.1f %% with Bayes",
                            100 * (1 - cv::countNonZero(otsu_binary) / pixels),
                            100 * (1 - cv::countNonZero(bayes_binary) / pixels)) << std::endl;
  } else {
    // The other methods still make sense, so the example goes on without it
    bayes = makePanel(cv::Mat::zeros(gray.size(), CV_8U), "BAYES (no threshold)");
    std::cout << "Bayes gives no threshold: " << fit.problem << std::endl;
  }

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
  // Row 1: Original | Binary     | Binary_Inv | Trunc
  // Row 2: ToZero   | ToZero_Inv | Triangle   | Adaptive
  // Row 3: Otsu     | Ridler     | Bayes      | Histogram
  // The last row gathers the three methods that separate two classes, next to
  // the histogram they work on
  const cv::Mat levels = histogramPanel(histogram, fit, otsu_value, original.size());
  cv::Mat row1, row2, row3, comparison;
  cv::hconcat(std::vector<cv::Mat>{original, binary, binary_inv, trunc}, row1);
  cv::hconcat(std::vector<cv::Mat>{to_zero, to_zero_inv, triangle, adaptive}, row2);
  cv::hconcat(std::vector<cv::Mat>{otsu, ridler, bayes, levels}, row3);
  cv::vconcat(std::vector<cv::Mat>{row1, row2, row3}, comparison);

  // Display results
  cv::imshow("Threshold Methods Comparison (global + adaptive)", comparison);
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
