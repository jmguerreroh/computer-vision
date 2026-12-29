/**
 * @file main.cpp
 * @brief Texture descriptors: first-order statistics, co-occurrence matrix, LBP
 * @author José Miguel Guerrero Hernández
 * @note This example describes three textures (sky, façade and aerial view, the
 *       crops of the book) in three ways, from the one that knows least about
 *       the layout of the pixels to the ones that depend on it:
 *         1. Statistics of the histogram: which gray levels there are
 *         2. Gray-level co-occurrence matrix (GLCM): which levels are found
 *            next to each other at a given distance and direction
 *         3. Local binary patterns (LBP): how each pixel compares with its
 *            eight neighbors
 *       The main modules of OpenCV have none of the last two, so both are
 *       written here by hand
 * @see Haralick, Shanmugam and Dinstein (1973) for the GLCM
 * @see Ojala, Pietikäinen and Mäenpää (2002) for the LBP
 *
 * Usage: ./12_02_texture
 *        ./12_02_texture my_texture.png
 *        ./12_02_texture --distance=16
 *        ./12_02_texture --help
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
const std::string FACADE = "../../data/building_facade.png";
const std::string AERIAL = "../../data/aerial_view.png";
constexpr int SIDE = 256;       // side of every crop, px
// Gray levels of the GLCM. With all 256 the matrix would have 65536 cells for
// about as many pairs of pixels, and would come out almost empty
constexpr int LEVELS = 32;
}  // namespace Config

/** @brief A texture and everything the example computes from it */
struct Texture
{
  std::string name;
  cv::Mat gray;                 // the crop, CV_8U
  cv::Mat glcm;                 // LEVELS x LEVELS probabilities, CV_64F
  cv::Mat codes;                // LBP code of every pixel, CV_8U
  cv::Mat histogram;            // of the codes, 1 x 256 probabilities, CV_64F
};

/** @brief Descriptors read from a co-occurrence matrix */
struct Haralick
{
  double energy = 0.0, contrast = 0.0, homogeneity = 0.0, entropy = 0.0;
  double correlation = 0.0;
};

/**
 * @brief Prints mean, standard deviation and entropy of the gray levels
 *
 * All three come from the histogram, so they would not change if the pixels
 * were shuffled at random: they do not see the texture, only its levels.
 */
void printFirstOrder(const Texture & texture)
{
  cv::Scalar mean, sigma;
  cv::meanStdDev(texture.gray, mean, sigma);

  std::vector<double> count(256, 0.0);
  for (int y = 0; y < texture.gray.rows; ++y) {
    for (int x = 0; x < texture.gray.cols; ++x) {
      count[texture.gray.at<uchar>(y, x)] += 1.0;
    }
  }
  double entropy = 0.0;
  for (double c : count) {
    if (c > 0.0) {
      const double p = c / static_cast<double>(texture.gray.total());
      entropy -= p * std::log2(p);
    }
  }
  std::cout << "  " << std::left << std::setw(12) << texture.name << std::right
            << std::setprecision(1) << std::setw(8) << mean[0] << std::setw(8) << sigma[0]
            << std::setprecision(2) << std::setw(10) << entropy << std::endl;
}

/**
 * @brief Co-occurrence matrix of a gray image, symmetric and normalized
 * @param gray Input image, CV_8U
 * @param offset Position of the neighbor relative to each pixel (the operator Q)
 * @return Matrix whose element (i, j) is the probability that a pixel of level i
 *         and its neighbor of level j form a pair
 */
cv::Mat cooccurrence(const cv::Mat & gray, const cv::Point & offset)
{
  cv::Mat matrix = cv::Mat::zeros(Config::LEVELS, Config::LEVELS, CV_64F);
  const cv::Rect image(0, 0, gray.cols, gray.rows);
  for (int y = 0; y < gray.rows; ++y) {
    for (int x = 0; x < gray.cols; ++x) {
      const cv::Point neighbor = cv::Point(x, y) + offset;
      if (!image.contains(neighbor)) {
        continue;
      }
      // From 256 levels down to LEVELS
      const int i = gray.at<uchar>(y, x) * Config::LEVELS / 256;
      const int j = gray.at<uchar>(neighbor) * Config::LEVELS / 256;
      // Each pair is counted from both ends. That makes the matrix symmetric, and
      // the neighbor on the right gives the same result as the one on the left
      matrix.at<double>(i, j) += 1.0;
      matrix.at<double>(j, i) += 1.0;
    }
  }
  const double pairs = cv::sum(matrix)[0];
  if (pairs > 0.0) {
    matrix /= pairs;
  }
  return matrix;
}

/** @brief Descriptors of a normalized, symmetric co-occurrence matrix */
Haralick describe(const cv::Mat & glcm)
{
  Haralick h;
  // Mean of the levels. The matrix is symmetric, so rows and columns share it
  double mu = 0.0;
  for (int i = 0; i < glcm.rows; ++i) {
    for (int j = 0; j < glcm.cols; ++j) {
      mu += i * glcm.at<double>(i, j);
    }
  }
  double variance = 0.0, covariance = 0.0;
  for (int i = 0; i < glcm.rows; ++i) {
    for (int j = 0; j < glcm.cols; ++j) {
      const double c = glcm.at<double>(i, j);
      // Squared distance to the diagonal, where the pairs of equal levels are
      const double d2 = (i - j) * (i - j);
      h.energy += c * c;
      h.contrast += d2 * c;
      h.homogeneity += c / (1.0 + d2);
      if (c > 0.0) {
        h.entropy -= c * std::log2(c);
      }
      variance += (i - mu) * (i - mu) * c;
      covariance += (i - mu) * (j - mu) * c;
    }
  }
  // In a region of a single level the correlation is 0/0: it is left at 0
  if (variance > 0.0) {
    h.correlation = covariance / variance;
  }
  return h;
}

/**
 * @brief LBP code of every pixel, comparing it with its 8 neighbors
 *
 * Each neighbor gives one bit: 1 if it is greater than or equal to the center. They
 * are read clockwise from the top-left corner, which is the least significant.
 * The pixels of the border have no 8 neighbors: the result is 2 px smaller
 */
cv::Mat localBinaryPatterns(const cv::Mat & gray)
{
  const std::vector<cv::Point> neighbors = {
    {-1, -1}, {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}};
  cv::Mat codes(gray.rows - 2, gray.cols - 2, CV_8U);
  for (int y = 1; y < gray.rows - 1; ++y) {
    for (int x = 1; x < gray.cols - 1; ++x) {
      const cv::Point center(x, y);
      int code = 0;
      for (std::size_t bit = 0; bit < neighbors.size(); ++bit) {
        if (gray.at<uchar>(center + neighbors[bit]) >= gray.at<uchar>(center)) {
          code |= 1 << bit;
        }
      }
      codes.at<uchar>(y - 1, x - 1) = static_cast<uchar>(code);
    }
  }
  return codes;
}

/**
 * @brief Histogram of the LBP codes, as probabilities
 *
 * This is the descriptor of the region. A code only talks about one pixel.
 */
cv::Mat codeHistogram(const cv::Mat & codes)
{
  cv::Mat histogram = cv::Mat::zeros(1, 256, CV_64F);
  for (int y = 0; y < codes.rows; ++y) {
    for (int x = 0; x < codes.cols; ++x) {
      histogram.at<double>(codes.at<uchar>(y, x)) += 1.0;
    }
  }
  return histogram / static_cast<double>(codes.total());
}

/**
 * @brief Chi-square distance between two histograms: 0 if equal, 1 if disjoint
 *
 * It is the symmetric version. cv::compareHist with HISTCMP_CHISQR divides by
 * the first histogram only, so it gives another value if they are swapped
 */
double chiSquare(const cv::Mat & a, const cv::Mat & b)
{
  double total = 0.0;
  for (int k = 0; k < a.cols; ++k) {
    const double p = a.at<double>(k), q = b.at<double>(k);
    if (p + q > 0.0) {
      total += 0.5 * (p - q) * (p - q) / (p + q);
    }
  }
  return total;
}

/** @brief Adds a panel to a row, with its name above and a gap on its right */
void addPanel(cv::Mat & row, const cv::Mat & panel, const std::string & name)
{
  cv::Mat color = panel;
  if (panel.channels() == 1) {
    cv::cvtColor(panel, color, cv::COLOR_GRAY2BGR);
  }
  cv::Mat framed;
  cv::copyMakeBorder(color, framed, 30, 8, 8, 8, cv::BORDER_CONSTANT,
    cv::Scalar(255, 255, 255));
  cv::putText(framed, name, cv::Point(8, 21), cv::FONT_HERSHEY_SIMPLEX, 0.6,
    cv::Scalar(40, 40, 40), 1, cv::LINE_AA);
  if (row.empty()) {
    row = framed;
  } else {
    cv::hconcat(row, framed, row);
  }
}

/** @brief The co-occurrence matrix in false color, level 0 at the top left */
cv::Mat drawMatrix(const cv::Mat & glcm)
{
  // In linear scale only the diagonal would be seen: the logarithm brings out
  // the cells with few pairs
  cv::Mat scaled;
  cv::log(1.0 + glcm * (Config::SIDE * Config::SIDE), scaled);
  cv::normalize(scaled, scaled, 0, 255, cv::NORM_MINMAX, CV_8U);
  cv::applyColorMap(scaled, scaled, cv::COLORMAP_INFERNO);
  // Without interpolation, so that every cell stays a square
  cv::resize(scaled, scaled, cv::Size(Config::SIDE, Config::SIDE), 0, 0, cv::INTER_NEAREST);
  return scaled;
}

/** @brief Bar chart of the 256 LBP codes; top is the value of a full-height bar */
cv::Mat drawHistogram(const cv::Mat & histogram, double top)
{
  cv::Mat chart(Config::SIDE / 2, 256, CV_8UC3, cv::Scalar(245, 245, 245));
  for (int k = 0; k < 256; ++k) {
    const int height = cvRound(histogram.at<double>(k) / top * (chart.rows - 1));
    cv::line(chart, cv::Point(k, chart.rows - 1), cv::Point(k, chart.rows - 1 - height),
      cv::Scalar(184, 87, 0));
  }
  return chart;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h   |   | Show this help message}"
    "{@input   |   | Image whose center is added as a fourth texture (optional)}"
    "{distance | 1 | Distance between the pixels of a pair in the GLCM, in pixels}");
  parser.about("Texture descriptors: first-order statistics, GLCM and LBP (chapter 12)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string image_path = parser.get<std::string>("@input");
  const int distance = parser.get<int>("distance");

  // Without this, a malformed value is reported by the parser but the example
  // carries on with the default, which is the hardest kind of failure to find
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  if (distance < 1 || distance >= Config::SIDE) {
    std::cerr << "Error: --distance must be between 1 and " << Config::SIDE - 1 << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // The textures: crops of the same size
  // ========================================
  const cv::Mat facade = cv::imread(
    cv::samples::findFile(Config::FACADE, false), cv::IMREAD_GRAYSCALE);
  const cv::Mat aerial = cv::imread(
    cv::samples::findFile(Config::AERIAL, false), cv::IMREAD_GRAYSCALE);
  if (facade.empty() || aerial.empty()) {
    std::cerr << "Error: Could not open or find the images!" << std::endl;
    return EXIT_FAILURE;
  }
  const cv::Size size(Config::SIDE, Config::SIDE);
  std::vector<Texture> textures(3);
  textures[0].name = "sky";
  textures[0].gray = facade(cv::Rect(cv::Point(900, 60), size));
  textures[1].name = "facade";
  textures[1].gray = facade(cv::Rect(cv::Point(280, 470), size));
  textures[2].name = "aerial view";
  textures[2].gray = aerial(cv::Rect(cv::Point(1060, 700), size));

  if (!image_path.empty()) {
    const cv::Mat input = cv::imread(
      cv::samples::findFile(image_path, false), cv::IMREAD_GRAYSCALE);
    if (input.empty()) {
      std::cerr << "Error: Could not open or find the image!" << std::endl;
      return EXIT_FAILURE;
    }
    if (input.cols < Config::SIDE || input.rows < Config::SIDE) {
      std::cerr << "Error: the image must be at least " << size << std::endl;
      return EXIT_FAILURE;
    }
    Texture own;
    own.name = "yours";
    own.gray = input(cv::Rect(cv::Point((input.cols - Config::SIDE) / 2,
        (input.rows - Config::SIDE) / 2), size));
    textures.push_back(own);
  }
  std::cout << std::fixed;

  // ========================================
  // 1. First-order statistics
  // ========================================
  std::cout << "First-order statistics (from the histogram)" << std::endl;
  std::cout << "                  mean   sigma   entropy" << std::endl;
  for (const Texture & t : textures) {
    printFirstOrder(t);
  }

  // ========================================
  // 2. Co-occurrence matrix
  // ========================================
  std::cout << "\nCo-occurrence matrix, neighbor " << distance << " px to the right ("
            << Config::LEVELS << " levels)" << std::endl;
  std::cout << "                energy  contrast  homogeneity  correlation  entropy" << std::endl;
  for (Texture & t : textures) {
    t.glcm = cooccurrence(t.gray, cv::Point(distance, 0));
    const Haralick h = describe(t.glcm);
    std::cout << "  " << std::left << std::setw(12) << t.name << std::right
              << std::setprecision(4) << std::setw(8) << h.energy
              << std::setprecision(1) << std::setw(10) << h.contrast
              << std::setprecision(3) << std::setw(13) << h.homogeneity
              << std::setw(13) << h.correlation
              << std::setprecision(2) << std::setw(9) << h.entropy << std::endl;
  }

  // The offset is the scale at which the texture is looked at: two textures that
  // are equally rough from one pixel to the next may differ further away
  const std::vector<int> distances = {1, 2, 4, 8, 16, 32};
  std::cout << "\nCorrelation against the distance of the neighbor" << std::endl;
  std::cout << "  distance    ";
  for (int d : distances) {
    std::cout << std::setw(8) << d;
  }
  std::cout << std::endl << std::setprecision(3);
  for (const Texture & t : textures) {
    std::cout << "  " << std::left << std::setw(12) << t.name << std::right;
    for (int d : distances) {
      std::cout << std::setw(8) << describe(cooccurrence(t.gray, cv::Point(d, 0))).correlation;
    }
    std::cout << std::endl;
  }

  // ========================================
  // 3. Local binary patterns
  // ========================================
  double top = 0.0;             // tallest bar, so that all charts share the scale
  for (Texture & t : textures) {
    t.codes = localBinaryPatterns(t.gray);
    t.histogram = codeHistogram(t.codes);
    double highest;
    cv::minMaxLoc(t.histogram, nullptr, &highest);
    top = std::max(top, highest);
  }
  std::cout << "\nChi-square distance between LBP histograms (0 = same texture)" << std::endl;
  for (std::size_t i = 0; i < textures.size(); ++i) {
    for (std::size_t j = i + 1; j < textures.size(); ++j) {
      std::cout << "  " << std::left << std::setw(26)
                << textures[i].name + " - " + textures[j].name << std::right
                << chiSquare(textures[i].histogram, textures[j].histogram) << std::endl;
    }
  }

  // ========================================
  // Display
  // ========================================
  cv::Mat crops, matrices, codes, charts;
  for (const Texture & t : textures) {
    addPanel(crops, t.gray, t.name);
    addPanel(matrices, drawMatrix(t.glcm), t.name);
    // The codes are 2 px smaller than the crop: the border puts them back, and the
    // columns line up with those of the charts
    cv::Mat padded;
    cv::copyMakeBorder(t.codes, padded, 1, 1, 1, 1, cv::BORDER_REPLICATE);
    addPanel(codes, padded, t.name);
    addPanel(charts, drawHistogram(t.histogram, top), "histogram");
  }
  cv::vconcat(codes, charts, codes);
  cv::imshow("Textures", crops);
  cv::imshow("Co-occurrence matrices", matrices);
  cv::imshow("LBP codes and histograms", codes);

  std::cout << "\nPress any key to exit..." << std::endl;
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
