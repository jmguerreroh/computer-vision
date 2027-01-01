/**
 * @file main.cpp
 * @brief Depth from a single image with MiDaS, compared with a measured
 *        disparity
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - cv::dnn::readNetFromONNX() with a depth network: the output is not a
 *   list of boxes nor a class per pixel, but one number per pixel
 * - What that number is: a relative inverse depth (a disparity up to an
 *   unknown scale s and shift t), not a distance in meters
 * - Fitting s and t by least squares against a measured disparity, and
 *   measuring how far the network still is once they are fitted
 *
 * Chapter 15 recovered depth with geometry: two cameras and a search along
 * the epipolar line. A network trained on many datasets can guess depth from
 * ONE image, from the cues a person uses with one eye closed (perspective,
 * known sizes, occlusion, shading). It answers in every pixel, but only up to
 * scale: one image cannot tell a model from a building.
 *
 * By default it runs on the left image of the Middlebury Aloe pair, whose
 * measured disparity (aloe_disparity.png) is the reference, at half resolution like
 * the book's chapter 15 and 18 figures. The model is MiDaS v2.1 small
 * (MIT license), which download_model.sh fetches (CMake runs it on build).
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
const char * MODEL = "../../data/models/midas/model-small.onnx";
constexpr int INPUT_SIZE = 256;      // The input MiDaS small was trained with
// ImageNet statistics, the normalization MiDaS expects
const cv::Scalar MEAN(0.485, 0.456, 0.406);
const cv::Scalar STD(0.229, 0.224, 0.225);
constexpr double ERROR_RANGE_PX = 30.0;  // Error colormap saturates here
constexpr int MAX_DISPLAY_SIDE = 520;    // Per panel on screen
const char * WINDOW_NAME = "Monocular depth (MiDaS)";
}

/**
 * @brief Builds the input blob: RGB, [0, 1], ImageNet normalization
 *
 * blobFromImage has no per-channel standard deviation, so the image is
 * normalized by hand first and then packed into NCHW with scalefactor 1.
 */
cv::Mat makeBlob(const cv::Mat & bgr)
{
  cv::Mat rgb, resized;
  cv::cvtColor(bgr, rgb, cv::COLOR_BGR2RGB);
  rgb.convertTo(rgb, CV_32FC3, 1.0 / 255.0);
  cv::resize(rgb, resized, cv::Size(Config::INPUT_SIZE, Config::INPUT_SIZE), 0, 0,
    cv::INTER_CUBIC);
  cv::subtract(resized, Config::MEAN, resized);
  cv::divide(resized, Config::STD, resized);
  return cv::dnn::blobFromImage(resized);
}

/**
 * @brief Least-squares s, t such that s * prediction + t ~ reference
 *
 * Only the pixels with a reference (mask) take part. The 2 x 2 normal
 * equations are written out: it is the same fit as a straight line.
 */
cv::Vec2d fitScaleShift(const cv::Mat & pred, const cv::Mat & ref, const cv::Mat & mask)
{
  double spp = 0, sp = 0, spr = 0, sr = 0, n = 0;
  for (int y = 0; y < pred.rows; ++y) {
    for (int x = 0; x < pred.cols; ++x) {
      if (!mask.at<uchar>(y, x)) {continue;}
      const double p = pred.at<float>(y, x), r = ref.at<float>(y, x);
      spp += p * p; sp += p; spr += p * r; sr += r; n += 1;
    }
  }
  const double det = spp * n - sp * sp;
  return {(spr * n - sp * sr) / det, (spp * sr - sp * spr) / det};
}

/** @brief Gray or color image reduced for the screen, with a title */
cv::Mat panel(const cv::Mat & image, const std::string & title)
{
  cv::Mat out = image.clone();
  if (out.channels() == 1) {cv::cvtColor(out, out, cv::COLOR_GRAY2BGR);}
  const int side = std::max(out.cols, out.rows);
  if (side > Config::MAX_DISPLAY_SIDE) {
    const double f = static_cast<double>(Config::MAX_DISPLAY_SIDE) / side;
    cv::resize(out, out, cv::Size(), f, f, cv::INTER_AREA);
  }
  cv::rectangle(out, {0, 0}, {out.cols, 26}, cv::Scalar(0, 0, 0), cv::FILLED);
  cv::putText(out, title, {8, 18}, cv::FONT_HERSHEY_SIMPLEX, 0.55,
    cv::Scalar(255, 255, 255), 1, cv::LINE_AA);
  return out;
}

/** @brief Disparity-like map to a colormap, between fixed limits */
cv::Mat colorize(const cv::Mat & values, double lo, double hi, const cv::Mat & mask = cv::Mat())
{
  cv::Mat u8;
  values.convertTo(u8, CV_8U, 255.0 / (hi - lo), -255.0 * lo / (hi - lo));
  cv::Mat color;
  cv::applyColorMap(u8, color, cv::COLORMAP_VIRIDIS);
  if (!mask.empty()) {color.setTo(cv::Scalar(200, 200, 200), ~mask);}
  return color;
}

int main(int argc, char ** argv)
{
  const std::string keys =
    "{help h  |            | Show this help message}"
    "{@input  | ../../data/aloe_left.jpg | Input image}"
    "{gt      | ../../data/aloe_disparity.png | Measured disparity, 0 = unknown (empty to skip)}"
    "{scale   | 0.5        | Resize factor applied to the image and the disparity}";
  cv::CommandLineParser parser(argc, argv, keys);
  parser.about("Depth from a single image with MiDaS (chapter 18)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const std::string input_path = parser.get<std::string>("@input");
  const std::string gt_path = parser.get<std::string>("gt");
  const double scale = parser.get<double>("scale");
  // Without this, a malformed value (--scale=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  if (scale <= 0.0) {
    std::cerr << "Error: --scale must be positive" << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // Model and image
  // ========================================
  cv::dnn::Net net;
  try {
    net = cv::dnn::readNetFromONNX(Config::MODEL);
  } catch (const cv::Exception &) {
    std::cerr << "Error: could not load " << Config::MODEL << ". Build the examples "
              << "(CMake runs download_model.sh) or run 'bash download_model.sh' in "
              << "this example's folder." << std::endl;
    return EXIT_FAILURE;
  }
  cv::Mat image = cv::imread(cv::samples::findFile(input_path, false));
  if (image.empty()) {
    std::cerr << "Error: could not read " << input_path << std::endl;
    return EXIT_FAILURE;
  }
  if (scale != 1.0) {cv::resize(image, image, cv::Size(), scale, scale);}

  // ========================================
  // Inference
  // ========================================
  net.setInput(makeBlob(image));
  net.forward();                           // the first pass includes set-up time
  cv::TickMeter timer;
  net.setInput(makeBlob(image));
  timer.start();
  cv::Mat out = net.forward();             // 1 x 256 x 256
  timer.stop();
  cv::Mat prediction(Config::INPUT_SIZE, Config::INPUT_SIZE, CV_32F, out.ptr<float>());
  cv::resize(prediction, prediction, image.size(), 0, 0, cv::INTER_CUBIC);
  double pmin, pmax;
  cv::minMaxLoc(prediction, &pmin, &pmax);
  std::cout << std::fixed << std::setprecision(0)
            << "Image " << image.cols << " x " << image.rows << ", inference "
            << timer.getTimeMilli() << " ms on the CPU\n"
            << "Network output between " << pmin << " and " << pmax
            << ": larger is closer, and there are no units\n";

  std::vector<cv::Mat> panels = {
    panel(image, "Image"),
    panel(colorize(prediction, pmin, pmax), "MiDaS output (relative)")};

  // ========================================
  // Comparison with the measured disparity
  // ========================================
  cv::Mat gt;
  if (!gt_path.empty()) {
    gt = cv::imread(cv::samples::findFile(gt_path, false), cv::IMREAD_GRAYSCALE);
  }
  if (!gt.empty() && scale != 1.0) {
    // Nearest neighbor, so no invented disparities appear next to the
    // unknown (0) pixels, and the values scale with the image
    cv::resize(gt, gt, cv::Size(), scale, scale, cv::INTER_NEAREST);
  }
  if (!gt.empty() && gt.size() == image.size()) {
    cv::Mat reference, mask = gt > 0;
    gt.convertTo(reference, CV_32F, scale);
    const cv::Vec2d st = fitScaleShift(prediction, reference, mask);
    cv::Mat fitted = prediction * st[0] + st[1];
    cv::Mat error = cv::abs(fitted - reference);

    std::vector<float> errors;
    for (int y = 0; y < error.rows; ++y) {
      for (int x = 0; x < error.cols; ++x) {
        if (mask.at<uchar>(y, x)) {errors.push_back(error.at<float>(y, x));}
      }
    }
    std::sort(errors.begin(), errors.end());
    double mean = 0;
    for (float e : errors) {mean += e;}
    mean /= errors.size();
    const auto above = std::count_if(errors.begin(), errors.end(),
        [](float e) {return e > 3.0f;});
    std::cout << std::setprecision(4) << "\nFitted against the reference: disparity = "
              << st[0] << " * output + " << std::setprecision(2) << st[1] << "\n"
              << "Error after the fit: mean " << mean << " px, median "
              << errors[errors.size() / 2] << " px, "
              << std::setprecision(1) << 100.0 * above / errors.size()
              << " % of the pixels above 3 px\n"
              << "(the fit used the reference itself, which a real system cannot do:\n"
              << " the scale has to come from another sensor or a known object)\n";

    double gmin, gmax;
    cv::minMaxLoc(reference, &gmin, &gmax, nullptr, nullptr, mask);
    panels.push_back(panel(colorize(reference, gmin, gmax, mask), "Measured disparity"));
    panels.push_back(panel(colorize(fitted, gmin, gmax), "MiDaS, s and t fitted"));
    cv::Mat error_color;
    cv::Mat error_u8;
    error.convertTo(error_u8, CV_8U, 255.0 / Config::ERROR_RANGE_PX);
    cv::applyColorMap(error_u8, error_color, cv::COLORMAP_INFERNO);
    error_color.setTo(cv::Scalar(200, 200, 200), ~mask);
    panels.push_back(panel(error_color, "Error, 0 to 30 px"));
  } else if (!gt_path.empty()) {
    std::cout << "\nNo comparison: " << gt_path << " is missing or does not match the "
              << "image size (use --gt= to skip it for other images)\n";
  }

  // ========================================
  // Visualization
  // ========================================
  cv::Mat top, bottom;
  cv::hconcat(std::vector<cv::Mat>(panels.begin(), panels.begin() + 2), top);
  if (panels.size() > 2) {
    cv::hconcat(std::vector<cv::Mat>(panels.begin() + 2, panels.end()), bottom);
    cv::Mat pad(top.rows, bottom.cols - top.cols, CV_8UC3, cv::Scalar(255, 255, 255));
    if (bottom.cols > top.cols) {cv::hconcat(top, pad, top);}
    cv::vconcat(top, bottom, top);
  }
  cv::imshow(Config::WINDOW_NAME, top);
  std::cout << "\nPress any key to quit." << std::endl;
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
