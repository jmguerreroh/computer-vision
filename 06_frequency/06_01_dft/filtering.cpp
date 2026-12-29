/**
 * @file filtering.cpp
 * @brief Low-pass and high-pass filters in the frequency domain
 * @author José Miguel Guerrero Hernández
 *
 * @details Follows the pipeline of the book: DFT, spectrum centered with
 *          fftShift, product by a mask H(u, v), shift undone and inverse DFT.
 *          Four masks with the same cutoff radius D0:
 *            - Ideal low-pass: 1 inside the circle of radius D0, 0 outside
 *            - Butterworth low-pass: 1 / (1 + (D / D0)^(2n)), the same circle
 *              with a smooth edge
 *            - Their high-pass counterparts, 1 - H
 *
 *          The abrupt cut of the ideal filter leaves rings around the shapes
 *          (ringing). The Butterworth one attenuates them.
 *
 * Usage: ./06_01_dft_filtering
 *        ./06_01_dft_filtering --d0=60
 *        ./06_01_dft_filtering my_photo.jpg --n=1
 *        ./06_01_dft_filtering --help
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
constexpr int PANEL_SIDE = 500;     // longest side of each panel on the screen, px
constexpr int MASK_SIDE = 250;      // side of each panel of the masks, px
}  // namespace

/** @brief A filter: its name and its centered mask H(u, v), CV_32F */
struct Filter
{
  std::string name;
  cv::Mat mask;
};

/**
 * @brief Computes the Discrete Fourier Transform of an image
 * @param image Input grayscale image
 * @return Complex matrix containing DFT result (real and imaginary parts)
 *
 * The DFT converts a spatial domain image to frequency domain.
 * The result is a complex matrix where each element contains:
 *   - Real part: cosine component amplitude
 *   - Imaginary part: sine component amplitude
 */
cv::Mat computeDFT(const cv::Mat & image)
{
  // Step 1: Expand image to optimal size for faster DFT computation
  // DFT is fastest when array size is a power of 2, or factors of 2, 3, and 5
  cv::Mat padded;
  // The sizes are also made even: fftShift swaps four equal quadrants, and
  // with an odd size it would have to crop a row or a column of the spectrum,
  // which the inverse DFT would then miss
  int optimal_rows = cv::getOptimalDFTSize(image.rows);
  int optimal_cols = cv::getOptimalDFTSize(image.cols);
  if (optimal_rows % 2) {optimal_rows = cv::getOptimalDFTSize(optimal_rows + 1);}
  if (optimal_cols % 2) {optimal_cols = cv::getOptimalDFTSize(optimal_cols + 1);}

  // Pad with zeros on the right and bottom borders
  cv::copyMakeBorder(image, padded,
                     0, optimal_rows - image.rows,
                     0, optimal_cols - image.cols,
                     cv::BORDER_CONSTANT, cv::Scalar::all(0));

  // Step 2: Create complex matrix with real and imaginary parts
  // Real part: the padded image converted to float
  cv::Mat real_part;
  padded.convertTo(real_part, CV_32F);

  // Imaginary part: zeros (input image has no imaginary component)
  cv::Mat imaginary_part = cv::Mat::zeros(padded.size(), CV_32F);

  // Step 3: Merge into a 2-channel complex matrix
  cv::Mat planes[] = {real_part, imaginary_part};
  cv::Mat complex_image;
  cv::merge(planes, 2, complex_image);

  // Step 4: Compute the DFT
  // DFT_COMPLEX_OUTPUT ensures output has both real and imaginary parts
  cv::dft(complex_image, complex_image, cv::DFT_COMPLEX_OUTPUT);

  return complex_image;
}

/**
 * @brief Shifts the zero-frequency component to the center of the spectrum
 * @param magI Input magnitude/complex image
 * @return Shifted image with DC component at center
 *
 * After DFT, the zero-frequency (DC) component is at the corners.
 * This function rearranges quadrants so DC is at the center,
 * which is the conventional way to display frequency spectra.
 *
 * Before shift:          After shift:
 * +-------+-------+      +-------+-------+
 * | Q0    | Q1    |      | Q3    | Q2    |
 * | (DC)  |       |      |       |       |
 * +-------+-------+  =>  +-------+-------+
 * | Q2    | Q3    |      | Q1    | Q0    |
 * |       |       |      |       | (DC)  |
 * +-------+-------+      +-------+-------+
 */
cv::Mat fftShift(const cv::Mat & magI)
{
  cv::Mat result = magI.clone();

  // Crop if odd number of rows or columns (computeDFT pads to even sizes, so
  // this only happens with a spectrum computed elsewhere)
  result = result(cv::Rect(0, 0, result.cols & -2, result.rows & -2));

  // Calculate center point
  int cx = result.cols / 2;
  int cy = result.rows / 2;

  // Define the four quadrants as ROIs (Region of Interest)
  cv::Mat q0(result, cv::Rect(0, 0, cx, cy));    // Top-Left
  cv::Mat q1(result, cv::Rect(cx, 0, cx, cy));   // Top-Right
  cv::Mat q2(result, cv::Rect(0, cy, cx, cy));   // Bottom-Left
  cv::Mat q3(result, cv::Rect(cx, cy, cx, cy));  // Bottom-Right

  // Swap quadrants diagonally
  cv::Mat tmp;
  q0.copyTo(tmp);  // Q0 <-> Q3
  q3.copyTo(q0);
  tmp.copyTo(q3);

  q1.copyTo(tmp);  // Q1 <-> Q2
  q2.copyTo(q1);
  tmp.copyTo(q2);

  return result;
}

/**
 * @brief Distance D(u, v) of every coefficient to the center of the spectrum
 * @param size Size of the spectrum, both sides even
 * @return CV_32F matrix, 0 at the center, where fftShift leaves the frequency (0, 0)
 */
cv::Mat distanceToCenter(const cv::Size & size)
{
  cv::Mat distance(size, CV_32F);
  for (int y = 0; y < size.height; ++y) {
    for (int x = 0; x < size.width; ++x) {
      distance.at<float>(y, x) = static_cast<float>(
        std::hypot(x - size.width / 2, y - size.height / 2));
    }
  }
  return distance;
}

/** @brief Ideal low-pass mask: 1 where D <= D0 and 0 elsewhere */
cv::Mat idealLowPass(const cv::Mat & distance, double d0)
{
  cv::Mat mask;
  cv::threshold(distance, mask, d0, 1.0, cv::THRESH_BINARY_INV);
  return mask;
}

/** @brief Butterworth low-pass mask of order n. It is 0.5 where D = D0, whatever n is */
cv::Mat butterworthLowPass(const cv::Mat & distance, double d0, int n)
{
  cv::Mat power;
  cv::pow(distance / d0, 2.0 * n, power);
  cv::Mat mask;
  cv::divide(1.0, 1.0 + power, mask);
  return mask;
}

/**
 * @brief Filters an image by multiplying its spectrum by a mask
 * @param centered Centered spectrum of the image, CV_32FC2
 * @param mask Centered mask, CV_32F, of the same size
 * @param size Size of the image, to remove the padding of the DFT
 * @return Filtered image, CV_32F, in gray levels
 */
cv::Mat applyFilter(const cv::Mat & centered, const cv::Mat & mask, const cv::Size & size)
{
  // The mask is real: as a complex matrix, its imaginary part is zero. It scales
  // the magnitude of each coefficient and leaves its phase as it was
  cv::Mat complex_mask;
  cv::merge(std::vector<cv::Mat>{mask, cv::Mat::zeros(mask.size(), CV_32F)}, complex_mask);
  cv::Mat product;
  cv::mulSpectrums(centered, complex_mask, product, 0);

  // DFT_SCALE applies the 1/(WH) of the inverse, so the result is in gray levels
  // and can be compared with the image. Stretching it to [0, 1] would hide what
  // goes beyond the original range
  cv::Mat filtered;
  cv::idft(fftShift(product), filtered, cv::DFT_SCALE | cv::DFT_REAL_OUTPUT);
  return filtered(cv::Rect(cv::Point(0, 0), size));
}

/** @brief Adds a panel to a row, reduced to a side and with its name above */
void addPanel(cv::Mat & row, const cv::Mat & gray, int side, const std::string & name)
{
  cv::Mat panel = gray;
  const double factor = static_cast<double>(side) / std::max(gray.cols, gray.rows);
  if (factor < 1.0) {
    cv::resize(gray, panel, cv::Size(), factor, factor, cv::INTER_AREA);
  }
  cv::cvtColor(panel, panel, cv::COLOR_GRAY2BGR);
  cv::copyMakeBorder(panel, panel, 30, 8, 8, 8, cv::BORDER_CONSTANT, cv::Scalar(225, 225, 225));
  cv::putText(panel, name, cv::Point(8, 21), cv::FONT_HERSHEY_SIMPLEX, 0.55,
    cv::Scalar(40, 40, 40), 1, cv::LINE_AA);
  if (row.empty()) {
    row = panel;
  } else {
    cv::hconcat(row, panel, row);
  }
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h |                       | Show this help message}"
    "{@input | ../../data/shapes.png | Input file}"
    "{d0     | 30                    | Cutoff radius D0, in coefficients of the spectrum}"
    "{n      | 2                     | Order of the Butterworth filters}");
  parser.about("Low-pass and high-pass filters in the frequency domain (chapter 6)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string image_path = parser.get<std::string>("@input");
  const double d0 = parser.get<double>("d0");
  const int n = parser.get<int>("n");

  // Without this, a malformed value is reported by the parser but the example
  // carries on with the default, which is the hardest kind of failure to find
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  if (!(d0 > 0.0) || n < 1) {
    std::cerr << "Error: --d0 must be positive and --n at least 1" << std::endl;
    return EXIT_FAILURE;
  }

  const cv::Mat image = cv::imread(
    cv::samples::findFile(image_path, false), cv::IMREAD_GRAYSCALE);
  if (image.empty()) {
    std::cerr << "Error: Could not open or find the image!" << std::endl;
    return EXIT_FAILURE;
  }

  // Spectrum with the frequency (0, 0) at the center, where the masks have it
  const cv::Mat centered = fftShift(computeDFT(image));
  const cv::Mat distance = distanceToCenter(centered.size());

  std::cout << "Image: " << image.cols << "x" << image.rows << "   Spectrum: "
            << centered.cols << "x" << centered.rows << std::endl;
  std::cout << "Cutoff radius D0 = " << d0 << ", Butterworth of order " << n << std::endl;

  const cv::Mat ideal = idealLowPass(distance, d0);
  const cv::Mat butterworth = butterworthLowPass(distance, d0, n);
  const std::vector<Filter> filters = {
    {"Ideal low-pass", ideal},
    {"Butterworth low-pass", butterworth},
    {"Ideal high-pass", 1.0 - ideal},
    {"Butterworth high-pass", 1.0 - butterworth}};

  // Only the center of the masks is shown, where they change
  const int side = std::min({cvRound(8 * d0), centered.cols, centered.rows});
  const cv::Rect middle((centered.cols - side) / 2, (centered.rows - side) / 2, side, side);

  std::cout << std::fixed << std::setprecision(1);
  std::cout << "\n                             min     max    mean" << std::endl;
  const auto print_range = [](const std::string & name, const cv::Mat & values) {
      double lowest, highest;
      cv::minMaxLoc(values, &lowest, &highest);
      // + 0.0 turns a mean of -0.0 into 0.0
      const double mean = std::round(cv::mean(values)[0] * 10.0) / 10.0 + 0.0;
      std::cout << "  " << std::left << std::setw(22) << name << std::right << std::setw(8)
                << lowest << std::setw(8) << highest << std::setw(8) << mean << std::endl;
    };
  print_range("Original", image);

  cv::Mat masks, low_pass, high_pass;
  for (std::size_t i = 0; i < filters.size(); ++i) {
    const cv::Mat filtered = applyFilter(centered, filters[i].mask, image.size());
    print_range(filters[i].name, filtered);

    cv::Mat mask;
    filters[i].mask(middle).convertTo(mask, CV_8U, 255.0);
    addPanel(masks, mask, MASK_SIDE, filters[i].name);

    // The high-pass filters remove the frequency (0, 0), the mean of the image:
    // the result has both signs, and 128 is added to see the negative half.
    // convertTo saturates what is left outside [0, 255]
    const bool is_high_pass = i >= 2;
    cv::Mat shown;
    filtered.convertTo(shown, CV_8U, 1.0, is_high_pass ? 128.0 : 0.0);
    addPanel(is_high_pass ? high_pass : low_pass, shown, PANEL_SIDE, filters[i].name);
  }

  cv::Mat original;
  addPanel(original, image, PANEL_SIDE, "Original");
  cv::imshow("Original Image", original);
  cv::imshow("Masks H(u, v)", masks);
  cv::imshow("Low-pass", low_pass);
  cv::imshow("High-pass (+128)", high_pass);

  std::cout << "\nPress any key to exit..." << std::endl;
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
