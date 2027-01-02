/**
 * @file horn_schunck.cpp
 * @brief Dense optical flow with the iterative scheme of Horn and Schunck
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - The method of Horn and Schunck, which OpenCV does not include: the flow
 *   that meets the optical flow constraint while being smooth everywhere
 * - The effect of alpha, the weight of that smoothness, measured against a
 *   scene whose motion is known: a textured disk moving over a still background
 * - The same scene with Farneback, the dense method of main.cpp
 * - Its limit: the constraint is a linear approximation, valid for small
 *   motions, and this scheme has no pyramid (try --shift=10)
 */

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/video.hpp>

namespace Config
{
constexpr int SIDE = 180;                    // The scene is SIDE x SIDE pixels
constexpr int RADIUS = 34;                   // Radius of the disk that moves
constexpr double TEXTURE_SIGMA = 2.2;        // Smoothing of the noise used as texture
constexpr int SEED = 7;                      // Same scene on every run
constexpr double ALPHAS[] = {0.5, 8.0, 30.0};
constexpr int ZOOM = 4;                      // On-screen pixels per pixel of the scene
constexpr int ARROW_STEP = 9;                // Pixels between arrows
constexpr double ARROW_LENGTH = 4.0;         // Arrows are drawn this many times longer
}

/** @brief Gaussian noise, smoothed so that its gradients span several pixels */
cv::Mat makeTexture(cv::RNG & rng, double mean, double deviation)
{
  cv::Mat texture(Config::SIDE, Config::SIDE, CV_32F);
  rng.fill(texture, cv::RNG::NORMAL, mean, deviation);
  cv::GaussianBlur(texture, texture, cv::Size(), Config::TEXTURE_SIGMA);
  return texture;
}

/**
 * @brief One frame: a still background and a disk moved horizontally
 * @param shift Displacement of the disk, in pixels. It can have decimals
 * @param disk Output mask of the disk
 */
cv::Mat makeFrame(
  const cv::Mat & background, const cv::Mat & texture, double shift, cv::Mat & disk)
{
  // The texture moves with the disk. Bilinear interpolation gives the
  // fractions of a pixel
  const cv::Mat move = (cv::Mat_<double>(2, 3) << 1, 0, shift, 0, 1, 0);
  cv::Mat moved;
  cv::warpAffine(texture, moved, move, texture.size(), cv::INTER_LINEAR, cv::BORDER_REFLECT);

  disk = cv::Mat::zeros(texture.size(), CV_8U);
  const double cx = Config::SIDE / 2.0 + shift, cy = Config::SIDE / 2.0;
  for (int y = 0; y < disk.rows; ++y) {
    for (int x = 0; x < disk.cols; ++x) {
      if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= Config::RADIUS * Config::RADIUS) {
        disk.at<uchar>(y, x) = 255;
      }
    }
  }

  cv::Mat frame = background.clone();
  moved.copyTo(frame, disk);
  frame.convertTo(frame, CV_8U);
  return frame;
}

/**
 * @brief Optical flow with the iterative scheme of Horn and Schunck
 * @param prev First frame, grayscale
 * @param next Second frame, grayscale
 * @param alpha Weight of the smoothness: larger gives a smoother field
 * @param iterations Number of iterations
 * @return CV_32FC2 image with the displacement (u, v) of each pixel
 */
cv::Mat hornSchunck(const cv::Mat & prev, const cv::Mat & next, double alpha, int iterations)
{
  // Spatial derivatives: the mean of both frames. The absolute values of
  // the Sobel mask add up to 8, so the sum of the two is divided by 16
  cv::Mat ix, iy, other, it;
  cv::Sobel(prev, ix, CV_32F, 1, 0);
  cv::Sobel(next, other, CV_32F, 1, 0);
  ix = (ix + other) / 16.0;
  cv::Sobel(prev, iy, CV_32F, 0, 1);
  cv::Sobel(next, other, CV_32F, 0, 1);
  iy = (iy + other) / 16.0;
  // Temporal derivative: the difference between them
  cv::subtract(next, prev, it, cv::noArray(), CV_32F);

  // Mean of the neighbors, without the pixel itself
  const cv::Mat neighbors = (cv::Mat_<float>(3, 3) <<
    1 / 12.0f, 1 / 6.0f, 1 / 12.0f,
    1 / 6.0f, 0.0f, 1 / 6.0f,
    1 / 12.0f, 1 / 6.0f, 1 / 12.0f);
  const cv::Mat denominator = alpha * alpha + ix.mul(ix) + iy.mul(iy);

  cv::Mat u = cv::Mat::zeros(prev.size(), CV_32F);
  cv::Mat v = cv::Mat::zeros(prev.size(), CV_32F);
  cv::Mat u_mean, v_mean;
  for (int k = 0; k < iterations; ++k) {
    cv::filter2D(u, u_mean, -1, neighbors);
    cv::filter2D(v, v_mean, -1, neighbors);
    // How far the mean is from meeting the constraint, and the step along the
    // gradient that corrects it
    const cv::Mat common = (ix.mul(u_mean) + iy.mul(v_mean) + it) / denominator;
    u = u_mean - ix.mul(common);
    v = v_mean - iy.mul(common);
  }
  cv::Mat flow;
  cv::merge(std::vector<cv::Mat>{u, v}, flow);
  return flow;
}

/** @brief Prints the mean error of a flow, and draws its vectors on the scene */
cv::Mat report(
  const std::string & name, const cv::Mat & flow, const cv::Mat & frame,
  const cv::Mat & disk, double shift)
{
  // The truth: (shift, 0) on the disk and (0, 0) on the background
  cv::Mat truth = cv::Mat::zeros(flow.size(), CV_32FC2);
  truth.setTo(cv::Scalar(shift, 0), disk);
  cv::Mat parts[2], error, length;
  cv::split(flow - truth, parts);
  cv::magnitude(parts[0], parts[1], error);
  cv::split(flow, parts);
  cv::magnitude(parts[0], parts[1], length);
  std::cout << std::left << std::setw(28) << name << std::right << std::fixed
            << std::setprecision(2) << std::setw(8) << cv::mean(error, disk)[0]
            << std::setw(10) << cv::mean(error, ~disk)[0]
            << std::setw(14) << cv::mean(length, disk)[0] << std::endl;

  cv::Mat view;
  cv::resize(frame, view, cv::Size(), Config::ZOOM, Config::ZOOM, cv::INTER_NEAREST);
  view = view * 0.5 + 110;     // pale, so that the arrows stand out
  cv::cvtColor(view, view, cv::COLOR_GRAY2BGR);
  const cv::Point center(Config::SIDE / 2 * Config::ZOOM, Config::SIDE / 2 * Config::ZOOM);
  cv::circle(view, center, Config::RADIUS * Config::ZOOM, cv::Scalar(60, 150, 40), 2,
    cv::LINE_AA);
  for (int y = Config::ARROW_STEP / 2; y < flow.rows; y += Config::ARROW_STEP) {
    for (int x = Config::ARROW_STEP / 2; x < flow.cols; x += Config::ARROW_STEP) {
      const cv::Point2f from(x, y), motion(flow.at<cv::Point2f>(y, x));
      cv::arrowedLine(view, from * Config::ZOOM,
        (from + motion * Config::ARROW_LENGTH) * Config::ZOOM,
        cv::Scalar(40, 40, 200), 2, cv::LINE_AA, 0, 0.3);
    }
  }
  return view;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h     |     | Show this help message}"
    "{shift s    | 1.5 | Motion of the disk between the two frames, in pixels}"
    "{iterations | 300 | Iterations of Horn-Schunck}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const double shift = parser.get<double>("shift");
  const int iterations = parser.get<int>("iterations");
  // Without this, a malformed value (--frames=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }
  if (iterations < 1) {
    std::cerr << "--iterations must be at least 1" << std::endl;
    return EXIT_FAILURE;
  }

  // ========================================
  // The scene: two frames whose motion is known
  // ========================================
  cv::RNG rng(Config::SEED);
  const cv::Mat background = makeTexture(rng, 128, 45);
  const cv::Mat texture = makeTexture(rng, 120, 55);
  cv::Mat disk, moved_disk;
  const cv::Mat prev = makeFrame(background, texture, 0.0, disk);
  const cv::Mat next = makeFrame(background, texture, shift, moved_disk);

  std::cout << "Disk of radius " << Config::RADIUS << " moving " << shift
            << " px over a still background, " << iterations << " iterations\n\n"
            << "                              mean error (px)     mean flow\n"
            << "                              inside   outside    inside (px)" << std::endl;

  // ========================================
  // Horn-Schunck with three weights of the smoothness, and Farneback
  // ========================================
  for (double alpha : Config::ALPHAS) {
    std::ostringstream name;
    name << "Horn-Schunck, alpha = " << alpha;
    const cv::Mat flow = hornSchunck(prev, next, alpha, iterations);
    cv::imshow(name.str(), report(name.str(), flow, prev, disk, shift));
  }

  cv::Mat flow;
  cv::calcOpticalFlowFarneback(prev, next, flow, 0.5, 3, 15, 3, 5, 1.2, 0);
  cv::imshow("Farneback", report("Farneback", flow, prev, disk, shift));

  std::cout << "\nThe circle marks the disk, and the arrows are "
            << std::setprecision(0) << Config::ARROW_LENGTH << " times longer than the motion.\n"
            << "Press any key to exit..." << std::endl;
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
