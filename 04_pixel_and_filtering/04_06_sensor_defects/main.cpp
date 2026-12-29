/**
 * @file main.cpp
 * @brief The three typical defects of a sensor, added to an image and then corrected
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates that each defect needs its own correction:
 * - Banding: columns with another gain. Their values are plausible, so there is
 *   nothing to detect pixel by pixel: the mean of each column is compared with
 *   the one of its surroundings
 * - Lost lines: whole rows without data. The mean of the row gives them away,
 *   and they are rebuilt from the healthy rows above and below
 * - Dead and hot pixels: stuck at 0 or 255. They are replaced with the median
 *   of their neighborhood (04_05)
 *
 * The defects are added by the example itself, so the original is known and
 * the error left after correcting them can be measured.
 *
 * @note The order matters. The lost lines are found by comparing means, which the
 *       banding would alter, and the median would mix the pixels of both.
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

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

// The defects are exaggerated on purpose: with the magnitudes of a real sensor
// they would hardly be seen on the screen. Positions and sizes are fractions of
// the image, so that another image gets them in the same place
namespace Config
{
constexpr double BAND_START = 0.400;     // First column of the band
constexpr double BAND_END = 0.494;       // First column after it
constexpr double BAND_GAIN = 1.55;       // Enough to saturate part of the band
constexpr double LINE_ROWS[] = {0.408, 0.625};  // First row of each lost group
constexpr double LINE_THICKNESS = 0.006;        // Rows of each group
constexpr int MIN_LINE_THICKNESS = 3;
constexpr double LINE_VALUE = 250.0;
constexpr int STUCK_BLOCKS = 120;        // Blocks at 0, and as many at 255
constexpr int STUCK_SIDE = 4;            // Side of each block, in pixels
constexpr int SEED = 7;                  // Same blocks on every run

constexpr double GAIN_TOLERANCE = 0.25;  // Columns whose gain differs less are left alone
constexpr double LINE_TOLERANCE = 25.0;  // Gray levels between a row and its surroundings
constexpr int MEDIAN_SIZE = 2 * STUCK_SIDE + 1;  // The block must not fill half the window
constexpr int DEVIATION = 40;            // Gray levels between a pixel and the median
constexpr int LOW = 2, HIGH = 253;       // Stuck: at one end of the range in every channel
}

/** @brief Sizes of the defects on a given image, in pixels */
struct Layout
{
  int band_start, band_end;
  std::vector<int> line_rows;
  int line_thickness;

  explicit Layout(const cv::Size & size)
  : band_start(cvRound(Config::BAND_START * size.width)),
    band_end(cvRound(Config::BAND_END * size.width)),
    line_thickness(std::max(Config::MIN_LINE_THICKNESS,
      cvRound(Config::LINE_THICKNESS * size.height)))
  {
    for (double row : Config::LINE_ROWS) {
      line_rows.push_back(cvRound(row * size.height));
    }
  }
};

/**
 * @brief Adds the three defects to an image
 * @param src Healthy image
 * @param layout Where they go
 * @param stuck Output mask: 255 on the dead and hot pixels
 * @return The defective image
 */
cv::Mat addDefects(const cv::Mat & src, const Layout & layout, cv::Mat & stuck)
{
  cv::Mat bad = src.clone();

  // Banding: a gain on some columns. convertTo saturates at 255, and what
  // saturates here is lost for good
  cv::Mat band = bad.colRange(layout.band_start, layout.band_end);
  band.convertTo(band, -1, Config::BAND_GAIN);

  // Lost lines: rows with no data at all
  for (int row : layout.line_rows) {
    bad.rowRange(row, std::min(row + layout.line_thickness, bad.rows))
    .setTo(cv::Scalar::all(Config::LINE_VALUE));
  }

  // Dead (0) and hot (255) pixels, in blocks so that they are visible
  stuck = cv::Mat::zeros(src.size(), CV_8U);
  cv::RNG rng(Config::SEED);
  for (double value : {0.0, 255.0}) {
    for (int i = 0; i < Config::STUCK_BLOCKS; ++i) {
      const int y = rng.uniform(0, src.rows - Config::STUCK_SIDE);
      const int x = rng.uniform(0, src.cols - Config::STUCK_SIDE);
      const cv::Rect block(x, y, Config::STUCK_SIDE, Config::STUCK_SIDE);
      bad(block).setTo(cv::Scalar::all(value));
      stuck(block).setTo(255);
    }
  }
  return bad;
}

/** @brief Median of profile[first, last), clipped to its ends */
double localMedian(const std::vector<double> & profile, int first, int last)
{
  first = std::max(first, 0);
  last = std::min(last, static_cast<int>(profile.size()));
  std::vector<double> window(profile.begin() + first, profile.begin() + last);
  const size_t half = window.size() / 2;
  std::nth_element(window.begin(), window.begin() + half, window.end());
  const double upper = window[half];
  if (window.size() % 2 == 1) {return upper;}
  return (upper + *std::max_element(window.begin(), window.begin() + half)) / 2.0;
}

/** @brief Mean of all the channels of a region */
double meanLevel(const cv::Mat & region)
{
  const cv::Scalar mean = cv::mean(region);
  double sum = 0;
  for (int c = 0; c < region.channels(); ++c) {sum += mean[c];}
  return sum / region.channels();
}

/**
 * @brief Divides each anomalous column by its estimated gain
 * @param columns Output: the columns that were corrected
 *
 * The window is much wider than the band. A window narrower than the defect
 * would take it for the content of the scene, and the gain would come out as 1.
 */
cv::Mat correctBanding(const cv::Mat & src, int band_width, std::vector<int> & columns)
{
  std::vector<double> profile(src.cols);
  for (int x = 0; x < src.cols; ++x) {profile[x] = meanLevel(src.col(x));}

  cv::Mat dst = src.clone();
  const int radius = 3 * band_width;
  columns.clear();
  for (int x = 0; x < src.cols; ++x) {
    const double around = localMedian(profile, x - radius, x + radius);
    const double gain = around > 0 ? profile[x] / around : 1.0;
    // A small difference is not a defect but the scene itself
    if (std::abs(gain - 1.0) <= Config::GAIN_TOLERANCE || gain <= 0) {continue;}
    cv::Mat column = dst.col(x);
    column.convertTo(column, -1, 1.0 / gain);
    columns.push_back(x);
  }
  return dst;
}

/**
 * @brief Rebuilds the lost rows from the healthy ones above and below
 * @param rows Output: how many rows were rebuilt
 */
cv::Mat correctLines(const cv::Mat & src, int thickness, int & rows)
{
  std::vector<double> profile(src.rows);
  for (int y = 0; y < src.rows; ++y) {profile[y] = meanLevel(src.row(y));}

  // Again, a window where the lost rows are a minority
  const int radius = std::max(5, 3 * thickness);
  std::vector<bool> lost(src.rows);
  for (int y = 0; y < src.rows; ++y) {
    const double around = localMedian(profile, y - radius, y + radius + 1);
    lost[y] = std::abs(profile[y] - around) > Config::LINE_TOLERANCE;
  }

  cv::Mat dst = src.clone();
  rows = 0;
  for (int y = 0; y < src.rows; ++y) {
    if (!lost[y]) {continue;}
    int above = y - 1, below = y + 1;
    while (above >= 0 && lost[above]) {--above;}
    while (below < src.rows && lost[below]) {++below;}
    if (above < 0) {above = below;}          // no healthy row on that side
    if (below >= src.rows) {below = above;}
    if (above < 0 || above >= src.rows) {break;}
    // Linear interpolation: the closer row weighs more
    const double w = above == below ? 0.0 : static_cast<double>(y - above) / (below - above);
    cv::addWeighted(src.row(above), 1.0 - w, src.row(below), w, 0.0, dst.row(y));
    ++rows;
  }
  return dst;
}

/**
 * @brief Replaces the dead and hot pixels with the median of their neighborhood
 * @param deviates Output mask: pixels far from the median, the first condition
 * @param flagged Output mask: those that are also saturated, the ones replaced
 */
cv::Mat correctStuckPixels(const cv::Mat & src, cv::Mat & deviates, cv::Mat & flagged)
{
  cv::Mat median, difference;
  cv::medianBlur(src, median, Config::MEDIAN_SIZE);
  cv::absdiff(src, median, difference);

  // First condition: far from the median in some channel
  std::vector<cv::Mat> channels;
  cv::split(difference, channels);
  cv::Mat worst = channels[0];
  for (size_t c = 1; c < channels.size(); ++c) {cv::max(worst, channels[c], worst);}
  deviates = worst > Config::DEVIATION;

  // Second condition: at one end of the range in all of them, which is what a
  // broken element of the sensor does
  cv::split(src, channels);
  cv::Mat saturated(src.size(), CV_8U, cv::Scalar(255));
  for (const cv::Mat & channel : channels) {
    saturated &= (channel <= Config::LOW) | (channel >= Config::HIGH);
  }
  flagged = deviates & saturated;

  cv::Mat dst = src.clone();
  median.copyTo(dst, flagged);
  return dst;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/aerial_view.png | Input file}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string filename = parser.get<std::string>("@input");

  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  const cv::Mat src = cv::imread(cv::samples::findFile(filename, false), cv::IMREAD_COLOR);
  if (src.empty()) {
    std::cerr << "Error: Could not open image!" << std::endl;
    std::cerr << "Usage: " << argv[0] << " [image_path]" << std::endl;
    return EXIT_FAILURE;
  }
  if (std::min(src.cols, src.rows) < 100) {
    std::cerr << "Error: the image is too small, use at least 100x100" << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // The defects
  // ========================================
  const Layout layout(src.size());
  cv::Mat stuck;
  const cv::Mat bad = addDefects(src, layout, stuck);

  // Channel values that the gain took beyond 255
  const cv::Mat band = src.colRange(layout.band_start, layout.band_end).clone().reshape(1);
  cv::Mat amplified;
  band.convertTo(amplified, CV_64F, Config::BAND_GAIN);
  const double saturated = 100.0 * cv::countNonZero(amplified > 255.0) / band.total();

  std::cout << std::fixed << std::setprecision(1)
            << "=== Sensor defects ===\n"
            << "Image: " << src.cols << "x" << src.rows << " pixels\n"
            << "Banding: columns " << layout.band_start << " to " << layout.band_end - 1
            << ", " << saturated << " % of the band saturated by the gain\n"
            << "Lost lines: " << layout.line_rows.size() << " groups of "
            << layout.line_thickness << " rows\n"
            << "Dead and hot pixels: " << cv::countNonZero(stuck) << "\n";

  // ========================================
  // The corrections, in this order
  // ========================================
  std::vector<int> columns;
  int rows = 0;
  cv::Mat deviates, flagged;
  const cv::Mat no_band = correctBanding(bad, layout.band_end - layout.band_start, columns);
  const cv::Mat no_lines = correctLines(no_band, layout.line_thickness, rows);
  const cv::Mat corrected = correctStuckPixels(no_lines, deviates, flagged);

  // ========================================
  // What was marked, and what error is left
  // ========================================
  const cv::Mat healthy = ~stuck;
  const int one = cv::countNonZero(deviates & healthy);
  const int both = cv::countNonZero(flagged & healthy);
  // Healthy columns whose content differs from their surroundings as much as a
  // defect would: the correction cannot tell them apart
  const auto outside = std::count_if(columns.begin(), columns.end(), [&layout](int x) {
        return x < layout.band_start || x >= layout.band_end;
      });
  std::cout << "\nCorrected: " << columns.size() << " columns (" << outside
            << " of them outside the band), " << rows << " rows and "
            << cv::countNonZero(flagged) << " pixels\n"
            << "Healthy pixels marked as dead or hot:\n"
            << "  far from the median:               " << one << " ("
            << 100.0 * one / src.total() << " % of the image)\n"
            << "  far from the median and saturated: " << both << "\n";

  cv::Mat error;
  cv::absdiff(corrected, src, error);
  cv::Mat inside = cv::Mat::zeros(src.size(), CV_8U);
  inside.colRange(layout.band_start, layout.band_end).setTo(255);
  const auto meanError = [&error](const cv::Mat & mask) {
      const cv::Scalar mean = cv::mean(error, mask);
      return (mean[0] + mean[1] + mean[2]) / 3.0;
    };
  std::cout << std::setprecision(2) << "Mean error against the original: " << meanError(~inside)
            << " levels outside the band, " << meanError(inside) << " inside\n"
            << "\nPress any key to exit..." << std::endl;

  // The healthy pixels each criterion would replace, in white on black
  cv::Mat marks;
  cv::hconcat(deviates & healthy, flagged & healthy, marks);

  showFit("1. With the three defects", bad);
  showFit("2. Banding corrected", no_band);
  showFit("3. Lost lines rebuilt", no_lines);
  showFit("4. Dead and hot pixels replaced", corrected);
  showFit("Healthy pixels marked: one condition (left) and both (right)", marks);
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
