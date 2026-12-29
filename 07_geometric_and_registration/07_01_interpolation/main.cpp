/**
 * @file main.cpp
 * @brief Interpolation methods, for enlarging and for shrinking an image
 * @author José Miguel Guerrero Hernández
 * @note This example compares the methods of cv::resize in two situations that
 *       fail for opposite reasons:
 *         1. Enlarging a 34x34 crop x10. Values are missing between the pixels
 *            and each method makes them up in its own way: INTER_NEAREST copies
 *            the closest one, INTER_LINEAR averages 4 and INTER_CUBIC weighs 16,
 *            some of them with a negative weight
 *         2. Shrinking some rings to 1/8. There are values to spare, and what
 *            matters is whether they are averaged (INTER_AREA) or thrown away
 *            (INTER_NEAREST), which gives aliasing
 *
 * Usage: ./07_01_interpolation
 *        ./07_01_interpolation my_photo.jpg --x=200 --y=120
 *        ./07_01_interpolation --help
 */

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
constexpr int CROP_SIDE = 34;       // side of the crop that is enlarged, px
constexpr int ENLARGE = 10;         // enlargement factor
constexpr int REDUCE = 8;           // the rings are shrunk to 1/REDUCE
const std::string CHART = "../../data/test_chart.png";
// The rings of the test chart: their frequency grows with the radius
const cv::Rect RINGS(260, 4, 248, 248);
}  // namespace Config

/** @brief An interpolation method and its name */
struct Method
{
  int flag;
  std::string name;
};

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

/** @brief Prints the lowest and the highest value of an image, over all its channels */
void printRange(const std::string & name, const cv::Mat & image)
{
  // cv::minMaxLoc takes one channel: reshape(1) lines the three up in a single
  // one without copying anything
  double lowest, highest;
  cv::minMaxLoc(image.reshape(1), &lowest, &highest);
  std::cout << "  " << std::left << std::setw(14) << name << std::right
            << std::setw(8) << lowest << std::setw(8) << highest << std::endl;
}

/**
 * @brief Enlarges a crop with the three methods and prints the range of each result
 * @param crop Small region of the photo, CV_8UC3
 * @return The three results side by side
 */
cv::Mat enlarge(const cv::Mat & crop)
{
  // In floating point. With CV_8U, cv::resize saturates the result to [0, 255]
  // and what the cubic adds beyond that range would go unnoticed
  cv::Mat crop_float;
  crop.convertTo(crop_float, CV_32F);

  std::cout << "\nEnlarging x" << Config::ENLARGE << ": " << crop.cols << "x" << crop.rows
            << " -> " << crop.cols * Config::ENLARGE << "x" << crop.rows * Config::ENLARGE
            << std::endl;
  std::cout << "                     min     max" << std::endl;
  printRange("crop", crop_float);

  const std::vector<Method> methods = {
    {cv::INTER_NEAREST, "INTER_NEAREST"},
    {cv::INTER_LINEAR, "INTER_LINEAR"},
    {cv::INTER_CUBIC, "INTER_CUBIC"}};
  cv::Mat row;
  for (const Method & method : methods) {
    cv::Mat enlarged;
    // An empty cv::Size asks cv::resize to work it out from the two factors
    cv::resize(crop_float, enlarged, cv::Size(), Config::ENLARGE, Config::ENLARGE, method.flag);

    // The first two return a pixel of the crop or an average with positive
    // weights, so they cannot leave its range. The cubic can: it overshoots
    // next to the edges
    printRange(method.name, enlarged);

    // The conversion saturates, which is what the screen needs
    enlarged.convertTo(enlarged, CV_8U);
    addPanel(row, enlarged, method.name);
  }
  return row;
}

/**
 * @brief Shrinks the rings by copying one pixel out of every 8, and by averaging
 * @param rings Crop of the test chart, CV_8U
 * @return The rings and the two results, enlarged back to the original size
 */
cv::Mat shrink(const cv::Mat & rings)
{
  const cv::Size small(rings.cols / Config::REDUCE, rings.rows / Config::REDUCE);
  std::cout << "\nShrinking to 1/" << Config::REDUCE << ": " << rings.cols << "x" << rings.rows
            << " -> " << small.width << "x" << small.height << std::endl;
  std::cout << "                    mean   sigma" << std::endl;

  const auto print_contrast = [](const std::string & name, const cv::Mat & image) {
      cv::Scalar mean, sigma;
      cv::meanStdDev(image, mean, sigma);
      std::cout << "  " << std::left << std::setw(14) << name << std::right
                << std::setw(8) << mean[0] << std::setw(8) << sigma[0] << std::endl;
    };

  cv::Mat row;
  addPanel(row, rings, "Rings (1:1)");
  print_contrast("rings", rings);

  // INTER_NEAREST keeps one pixel of every 8x8 block and does not look at the
  // other 63. The outer rings are too thin for the new grid, and they come back
  // as a pattern that is not in the image: aliasing.
  // INTER_AREA averages the block. The rings that do not fit become gray
  const std::vector<Method> methods = {
    {cv::INTER_NEAREST, "INTER_NEAREST"}, {cv::INTER_AREA, "INTER_AREA"}};
  for (const Method & method : methods) {
    cv::Mat reduced;
    cv::resize(rings, reduced, small, 0, 0, method.flag);
    print_contrast(method.name, reduced);

    // Back to the original size only to see it, and with INTER_NEAREST so that
    // every pixel of the small image is a flat square: any other method would
    // add its own smoothing
    cv::Mat zoomed;
    cv::resize(reduced, zoomed, rings.size(), 0, 0, cv::INTER_NEAREST);
    addPanel(row, zoomed, method.name);
  }
  return row;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h |                       | Show this help message}"
    "{@input | ../../data/fruits.jpg | Input file}"
    "{x      | 150                   | Left column of the 34x34 crop that is enlarged}"
    "{y      | 291                   | Top row of the crop}");
  parser.about("Interpolation methods, for enlarging and for shrinking (chapter 7)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string image_path = parser.get<std::string>("@input");
  const cv::Rect zone(parser.get<int>("x"), parser.get<int>("y"),
    Config::CROP_SIDE, Config::CROP_SIDE);

  // Without this, a malformed value is reported by the parser but the example
  // carries on with the default, which is the hardest kind of failure to find
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  const cv::Mat photo = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_COLOR);
  const cv::Mat chart = cv::imread(
    cv::samples::findFile(Config::CHART, false), cv::IMREAD_GRAYSCALE);
  if (photo.empty() || chart.empty()) {
    std::cerr << "Error: Could not open or find the images!" << std::endl;
    return EXIT_FAILURE;
  }
  // The intersection with the photo is the crop itself only if it fits inside
  if ((zone & cv::Rect(cv::Point(0, 0), photo.size())) != zone) {
    std::cerr << "Error: the crop does not fit in a " << photo.cols << "x" << photo.rows
              << " image" << std::endl;
    return EXIT_FAILURE;
  }
  std::cout << std::fixed << std::setprecision(1);

  // ========================================
  // 1. Enlarging: values are missing
  // ========================================
  const cv::Mat enlarged = enlarge(photo(zone));

  // ========================================
  // 2. Shrinking: values are left over
  // ========================================
  const cv::Mat shrunk = shrink(chart(Config::RINGS));

  // ========================================
  // Display
  // ========================================
  cv::Mat marked = photo.clone();
  cv::rectangle(marked, zone, cv::Scalar(0, 0, 255), 2);
  cv::imshow("Photo and crop", marked);
  cv::imshow("Enlarged x10", enlarged);
  cv::imshow("Shrunk to 1/8", shrunk);

  std::cout << "\nPress any key to exit..." << std::endl;
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
