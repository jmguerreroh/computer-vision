/**
 * @file main.cpp
 * @brief Image moments calculation for contour analysis using OpenCV
 * @author José Miguel Guerrero Hernández
 * @note This example demonstrates how to compute spatial, central, and
 *       normalized central moments from contours, as well as area and perimeter
 * @see https://docs.opencv.org/4.x/d8/d23/classcv_1_1Moments.html
 */

#include <string>
#include <algorithm>
#include <cstdlib>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <iomanip>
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
// Preprocessing parameters
constexpr int GAUSSIAN_KERNEL_SIZE = 5;
constexpr double GAUSSIAN_SIGMA = 0.0;

// Contour filtering: drops the specks that the threshold may leave
constexpr double MIN_CONTOUR_AREA = 150.0;

// Display parameters
constexpr size_t MAX_MOMENTS_DISPLAY = 3;
constexpr int CENTROID_RADIUS = 5;
constexpr int CONTOUR_THICKNESS = 2;
constexpr double TEXT_FONT_SCALE = 0.4;
constexpr int TEXT_THICKNESS = 1;
constexpr int TEXT_OFFSET_X = 10;
constexpr int TEXT_OFFSET_Y = -10;
}

/**
 * @brief Display all moment values for a given contour
 * @param moments Moments structure containing spatial, central, and normalized moments
 *
 * On an image, the moments are sums over the pixels with the intensity as mass:
 * - Spatial moments: m_ij = sum(I(x,y) * x^i * y^j)
 * - Central moments: mu_ij = sum(I(x,y) * (x - x_bar)^i * (y - y_bar)^j)
 * On a contour, as here, cv::moments integrates over the polygon it encloses
 * (Green's theorem), so m00 is the area of that polygon, the same value as
 * cv::contourArea, and not a count of pixels
 * - Normalized central moments: nu_ij = mu_ij / m00^((i+j)/2 + 1)
 */
void displayMoments(const cv::Moments & moments)
{
  std::cout << "  Spatial moments:" << std::endl;
  std::cout << "    m00 = " << std::fixed << std::setprecision(2) << moments.m00
            << ", m10 = " << moments.m10 << ", m01 = " << moments.m01 << std::endl;
  std::cout << "    m20 = " << moments.m20 << ", m11 = " << moments.m11
            << ", m02 = " << moments.m02 << std::endl;
  std::cout << "    m30 = " << moments.m30 << ", m21 = " << moments.m21
            << ", m12 = " << moments.m12 << ", m03 = " << moments.m03 << std::endl;

  std::cout << "  Central moments:" << std::endl;
  std::cout << "    mu20 = " << moments.mu20 << ", mu11 = " << moments.mu11
            << ", mu02 = " << moments.mu02 << std::endl;
  std::cout << "    mu30 = " << moments.mu30 << ", mu21 = " << moments.mu21
            << ", mu12 = " << moments.mu12 << ", mu03 = " << moments.mu03 << std::endl;

  std::cout << "  Normalized central moments:" << std::endl;
  // Dividing by a power of the area leaves values far below 0.01, which would
  // all print as 0.00 with the two decimals used above
  std::cout << std::scientific;
  std::cout << "    nu20 = " << moments.nu20 << ", nu11 = " << moments.nu11
            << ", nu02 = " << moments.nu02 << std::endl;
  std::cout << "    nu30 = " << moments.nu30 << ", nu21 = " << moments.nu21
            << ", nu12 = " << moments.nu12 << ", nu03 = " << moments.nu03 << std::endl;
  std::cout << std::fixed;
}

/**
 * @brief Calculate centroid from spatial moments
 * @param moments Moments structure
 * @return Centroid point (x̄, ȳ) = (m10/m00, m01/m00)
 */
cv::Point2f calculateCentroid(const cv::Moments & moments)
{
  if (moments.m00 != 0) {
    return cv::Point2f(
      static_cast<float>(moments.m10 / moments.m00),
      static_cast<float>(moments.m01 / moments.m00)
    );
  }
  return cv::Point2f(0.0f, 0.0f);
}

/**
 * @brief Filter contours by minimum area
 * @param contours Input contours
 * @param minArea Minimum area threshold
 * @return Filtered contours
 */
std::vector<std::vector<cv::Point>> filterContoursByArea(
  const std::vector<std::vector<cv::Point>> & contours,
  double minArea)
{
  std::vector<std::vector<cv::Point>> filtered;
  for (const auto & contour : contours) {
    if (cv::contourArea(contour) > minArea) {
      filtered.push_back(contour);
    }
  }
  return filtered;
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
  cv::GaussianBlur(gray, blurred,
                   cv::Size(Config::GAUSSIAN_KERNEL_SIZE, Config::GAUSSIAN_KERNEL_SIZE),
                   Config::GAUSSIAN_SIGMA);

  // ========================================
  // Segmentation and Contour Finding
  // ========================================
  // The moments describe a region, so the contours come from a segmentation and
  // not from an edge detector, whose strokes enclose only themselves. Otsu picks
  // the threshold, inverted because the coins are darker than the background,
  // and RETR_EXTERNAL keeps the outer contour of each region: one per coin
  cv::Mat binary;
  cv::threshold(blurred, binary, 0, 255, cv::THRESH_BINARY_INV | cv::THRESH_OTSU);

  std::vector<std::vector<cv::Point>> contours;
  cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
  std::cout << "Total contours found: " << contours.size() << std::endl;

  // Filter out small contours to remove noise
  const auto filtered_contours = filterContoursByArea(contours, Config::MIN_CONTOUR_AREA);
  std::cout << "Contours after filtering (area > " << Config::MIN_CONTOUR_AREA << "): "
            << filtered_contours.size() << "\n" << std::endl;

  // ========================================
  // Calculate Moments and Centroids
  // ========================================
  // cv::moments calculates all spatial, central, and normalized moments up to 3rd order
  std::vector<cv::Moments> moments(filtered_contours.size());
  std::vector<cv::Point2f> centroids(filtered_contours.size());

  for (size_t i = 0; i < filtered_contours.size(); ++i) {
    moments[i] = cv::moments(filtered_contours[i]);
    centroids[i] = calculateCentroid(moments[i]);
  }

  // ========================================
  // Visualization
  // ========================================
  // Draw colored contours on black background
  cv::Mat contours_colored = cv::Mat::zeros(binary.size(), CV_8UC3);
  // cv::RNG with a fixed seed: same colors on every run (reproducible
  // figures for the book, unlike rand() without srand())
  cv::RNG rng(12345);
  for (size_t i = 0; i < filtered_contours.size(); ++i) {
    const cv::Scalar color(rng.uniform(0, 256), rng.uniform(0, 256), rng.uniform(0, 256));
    cv::drawContours(contours_colored, filtered_contours, static_cast<int>(i),
                     color, cv::FILLED, cv::LINE_8);
  }

  // Draw contours with centroids on original image
  cv::Mat image_with_centroids = src.clone();
  for (size_t i = 0; i < filtered_contours.size(); ++i) {
    // Draw contour outline in green
    cv::drawContours(image_with_centroids, filtered_contours, static_cast<int>(i),
                     cv::Scalar(0, 255, 0), Config::CONTOUR_THICKNESS, cv::LINE_8);

    // Draw centroid as red circle
    cv::circle(image_with_centroids, centroids[i],
               Config::CENTROID_RADIUS, cv::Scalar(0, 0, 255), cv::FILLED);

    // Add centroid coordinates as text
    const std::string coord_text = "(" +
      std::to_string(static_cast<int>(centroids[i].x)) + "," +
      std::to_string(static_cast<int>(centroids[i].y)) + ")";
    cv::putText(image_with_centroids, coord_text,
                cv::Point(centroids[i].x + Config::TEXT_OFFSET_X,
                         centroids[i].y + Config::TEXT_OFFSET_Y),
                cv::FONT_HERSHEY_SIMPLEX, fontFor(image_with_centroids, Config::TEXT_FONT_SCALE),
                cv::Scalar(0, 0, 0), Config::TEXT_THICKNESS);
  }

  // ========================================
  // Console Output: Detailed Moments
  // ========================================
  const size_t num_to_display = std::min(Config::MAX_MOMENTS_DISPLAY, filtered_contours.size());

  std::cout << "========================================" << std::endl;
  std::cout << "Detailed Moments Information" << std::endl;
  std::cout << "========================================" << std::endl;

  for (size_t i = 0; i < num_to_display; ++i) {
    std::cout << "\nContour #" << i << ":" << std::endl;
    std::cout << "  Centroid: (" << std::fixed << std::setprecision(2)
              << centroids[i].x << ", " << centroids[i].y << ")" << std::endl;
    displayMoments(moments[i]);
  }

  if (filtered_contours.size() > num_to_display) {
    std::cout << "\n(Showing only first " << num_to_display
              << " of " << filtered_contours.size() << " contours)" << std::endl;
  }

  // ========================================
  // Console Output: Area and Perimeter
  // ========================================
  std::cout << "\n========================================" << std::endl;
  std::cout << "Area and Perimeter Summary" << std::endl;
  std::cout << "========================================" << std::endl;
  std::cout << std::fixed << std::setprecision(2);

  for (size_t i = 0; i < filtered_contours.size(); ++i) {
    const double area_moment = moments[i].m00;
    const double area_opencv = cv::contourArea(filtered_contours[i]);
    const double perimeter = cv::arcLength(filtered_contours[i], true);

    std::cout << "Contour #" << std::setw(2) << i << " | "
              << "Area (m00): " << std::setw(8) << area_moment << " | "
              << "Area (cv): " << std::setw(8) << area_opencv << " | "
              << "Perimeter: " << std::setw(8) << perimeter << std::endl;
  }
  std::cout << "========================================\n" << std::endl;

  // ========================================
  // Display Results
  // ========================================
  showFit("Original Image", src);
  showFit("Grayscale", gray);
  showFit("Gaussian Blur", blurred);
  showFit("Binary (Otsu)", binary);
  showFit("Colored Contours", contours_colored);
  showFit("Contours with Centroids", image_with_centroids);

  std::cout << "Press any key to exit..." << std::endl;
  cv::waitKey(0);
  cv::destroyAllWindows();

  return EXIT_SUCCESS;
}
