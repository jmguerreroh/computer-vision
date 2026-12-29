/**
 * @file main.cpp
 * @brief Handwritten digits classified with a small convolutional network
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - The complete cycle of a network: train.py trains it with PyTorch and exports
 *   it to ONNX, and this program loads it with cv::dnn and uses it
 * - Classifying many images at once: cv::dnn::blobFromImages packs them in a
 *   single 4D blob (batch, channels, rows, columns)
 * - Looking at the errors, and not only at the accuracy: the confusion matrix,
 *   the pair of digits that is confused most, and some of the failures
 *
 * The test set is the one of 17_04_digits_classification: the 2500 digits in
 * the right half of data/digits.png. The network was trained without them, so
 * its accuracy can be compared with the k-NN and the SVM of that example.
 *
 * The trained network is data/digits_cnn.onnx, and it is in the repository:
 * PyTorch is only needed to train it again.
 */

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
constexpr int CELL_SIZE = 20;     // Each digit is a 20x20 pixel cell
constexpr int NUM_CLASSES = 10;   // Digits 0..9
constexpr int BATCH_SIZE = 100;   // Digits per pass through the network
constexpr int SHOWN_COLUMNS = 10;  // Grid of failures on the screen
constexpr int SHOWN_ROWS = 4;
constexpr int SHOWN_SIDE = 80;    // Side of a digit in that grid, in pixels
}

/** @brief A classified digit: what it is and what the network says */
struct Result
{
  cv::Mat image;
  int truth;
  int predicted;
  double probability;  // of the predicted digit
};

/** @brief Cuts out the right half of the mosaic, five rows of cells per digit */
std::vector<Result> loadTestSet(const cv::Mat & mosaic)
{
  const int rows = mosaic.rows / Config::CELL_SIZE;
  const int columns = mosaic.cols / Config::CELL_SIZE;
  const int rows_per_digit = std::max(1, rows / Config::NUM_CLASSES);

  std::vector<Result> digits;
  for (int row = 0; row < rows_per_digit * Config::NUM_CLASSES; ++row) {
    for (int column = columns / 2; column < columns; ++column) {
      const cv::Rect cell(column * Config::CELL_SIZE, row * Config::CELL_SIZE,
        Config::CELL_SIZE, Config::CELL_SIZE);
      digits.push_back({mosaic(cell), row / rows_per_digit, -1, 0.0});
    }
  }
  return digits;
}

/** @brief Runs the network on all the digits and fills in its answer */
void classify(cv::dnn::Net & net, std::vector<Result> & digits)
{
  for (size_t first = 0; first < digits.size(); first += Config::BATCH_SIZE) {
    const size_t last = std::min(digits.size(), first + Config::BATCH_SIZE);
    std::vector<cv::Mat> images;
    for (size_t i = first; i < last; ++i) {
      images.push_back(digits[i].image);
    }

    // The same preprocessing as in training: gray levels in [0, 1], nothing else.
    // A network fed in another way does not fail, it just gets worse
    net.setInput(cv::dnn::blobFromImages(images, 1.0 / 255.0));

    // One row per digit and one column per class
    const cv::Mat scores = net.forward();
    for (size_t i = first; i < last; ++i) {
      const cv::Mat row = scores.row(static_cast<int>(i - first));
      cv::Point best;
      cv::minMaxLoc(row, nullptr, nullptr, nullptr, &best);
      digits[i].predicted = best.x;

      // Softmax turns the scores into probabilities. The highest score is
      // subtracted first so that the exponential does not overflow
      cv::Mat exponentials;
      cv::exp(row - row.at<float>(best), exponentials);
      digits[i].probability = 1.0 / cv::sum(exponentials)[0];
    }
  }
}

/** @brief Confusion matrix: one row per true digit, one column per predicted digit */
cv::Mat confusionMatrix(const std::vector<Result> & digits)
{
  cv::Mat confusion = cv::Mat::zeros(Config::NUM_CLASSES, Config::NUM_CLASSES, CV_32S);
  for (const Result & digit : digits) {
    ++confusion.at<int>(digit.truth, digit.predicted);
  }
  return confusion;
}

void printReport(const cv::Mat & confusion)
{
  const int total = static_cast<int>(cv::sum(confusion)[0]);
  const int correct = static_cast<int>(cv::trace(confusion)[0]);
  std::cout << cv::format("Accuracy on the test set: %.2f %% (%d of %d)",
                          100.0 * correct / total, correct, total) << std::endl;

  std::cout << "\nConfusion matrix (rows = truth, columns = predicted):\n\n     ";
  for (int j = 0; j < Config::NUM_CLASSES; ++j) {
    std::cout << cv::format("%5d", j);
  }
  std::cout << "  | recall" << std::endl;
  for (int i = 0; i < Config::NUM_CLASSES; ++i) {
    std::cout << cv::format("%3d |", i);
    for (int j = 0; j < Config::NUM_CLASSES; ++j) {
      std::cout << cv::format("%5d", confusion.at<int>(i, j));
    }
    std::cout << cv::format("  | %.1f %%", 100.0 * confusion.at<int>(i, i) /
                            std::max(1.0, cv::sum(confusion.row(i))[0])) << std::endl;
  }

  // A pair is confused in both directions: a 4 taken for a 9 and a 9 for a 4
  int a = 0, b = 1;
  const auto errors = [&confusion](int i, int j) {
      return confusion.at<int>(i, j) + confusion.at<int>(j, i);
    };
  for (int i = 0; i < Config::NUM_CLASSES; ++i) {
    for (int j = i + 1; j < Config::NUM_CLASSES; ++j) {
      if (errors(i, j) > errors(a, b)) {
        a = i;
        b = j;
      }
    }
  }
  std::cout << cv::format("\nMost confused pair: %d and %d, %d errors "
                          "(%d taken for %d: %d, %d taken for %d: %d)", a, b, errors(a, b),
                          a, b, confusion.at<int>(a, b), b, a, confusion.at<int>(b, a))
            << std::endl;
}

/** @brief Grid with the failures the network was most sure about */
cv::Mat drawFailures(std::vector<Result> failures)
{
  std::stable_sort(failures.begin(), failures.end(),
    [](const Result & a, const Result & b) {return a.probability > b.probability;});

  constexpr int CAPTION = 22;
  cv::Mat canvas(Config::SHOWN_ROWS * (Config::SHOWN_SIDE + CAPTION),
    Config::SHOWN_COLUMNS * Config::SHOWN_SIDE, CV_8UC3, cv::Scalar(60, 60, 60));
  const size_t shown = std::min(failures.size(),
      static_cast<size_t>(Config::SHOWN_ROWS * Config::SHOWN_COLUMNS));
  for (size_t i = 0; i < shown; ++i) {
    const cv::Point corner(static_cast<int>(i % Config::SHOWN_COLUMNS) * Config::SHOWN_SIDE,
      static_cast<int>(i / Config::SHOWN_COLUMNS) * (Config::SHOWN_SIDE + CAPTION));
    cv::Mat digit;
    cv::resize(failures[i].image, digit, cv::Size(Config::SHOWN_SIDE - 2, Config::SHOWN_SIDE - 2),
      0, 0, cv::INTER_NEAREST);
    cv::cvtColor(digit, digit, cv::COLOR_GRAY2BGR);
    digit.copyTo(canvas(cv::Rect(corner + cv::Point(1, 1), digit.size())));
    cv::putText(canvas, cv::format("%d as %d", failures[i].truth, failures[i].predicted),
      corner + cv::Point(8, Config::SHOWN_SIDE + 15), cv::FONT_HERSHEY_SIMPLEX, 0.5,
      cv::Scalar(255, 255, 255), 1, cv::LINE_AA);
  }
  return canvas;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/digits.png | Mosaic of digits}"
    "{model  | ../../data/digits_cnn.onnx | Network written by train.py}");
  parser.about("Handwritten digits with a convolutional network (chapter 18)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string image_path = parser.get<std::string>("@input");
  const std::string model_path = parser.get<std::string>("model");

  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  const cv::Mat mosaic = cv::imread(cv::samples::findFile(image_path, false),
                                    cv::IMREAD_GRAYSCALE);
  if (mosaic.empty()) {
    std::cerr << "Error: Could not open or find the image!" << std::endl;
    std::cerr << "Path: " << image_path << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // The network
  // ========================================
  cv::dnn::Net net;
  try {
    net = cv::dnn::readNetFromONNX(model_path);
  } catch (const cv::Exception & e) {
    std::cerr << "Error: Could not load the network " << model_path << std::endl;
    std::cerr << e.what() << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // Classification of the test set
  // ========================================
  std::vector<Result> digits = loadTestSet(mosaic);
  if (digits.empty()) {
    std::cerr << "Error: the image has no digits" << std::endl;
    return EXIT_FAILURE;
  }
  cv::TickMeter clock;
  clock.start();
  classify(net, digits);
  clock.stop();
  std::cout << cv::format("%zu digits classified in %.0f ms", digits.size(),
                          clock.getTimeMilli()) << std::endl;
  printReport(confusionMatrix(digits));

  // ========================================
  // Visualization: the errors it was most sure about
  // ========================================
  std::vector<Result> failures;
  std::copy_if(digits.begin(), digits.end(), std::back_inserter(failures),
    [](const Result & digit) {return digit.truth != digit.predicted;});
  cv::imshow("Failures (truth as predicted)", drawFailures(failures));
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
