/**
 * @file points_lines.cpp
 * @brief Detection of isolated points and of lines in four orientations with 3x3 masks
 * @author José Miguel Guerrero Hernández
 *
 * @note The five masks add up to zero, so they do not respond where the image is
 *       flat. The scene is synthetic on purpose: with one line per orientation and
 *       four isolated points, what each mask answers to can be counted.
 *       - A line mask gives its maximum on the lines of its orientation and
 *         exactly zero along the other three
 *       - The point mask is not that selective: it is the 8-connected Laplacian of
 *         main.cpp, and it responds to any pixel that differs from its
 *         neighbors, lines included. What isolates the points is the threshold
 */

#include <cstdlib>
#include <iostream>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr int SIDE = 200;
constexpr int BACKGROUND = 60;
constexpr int STROKE = 200;

struct Line
{
  std::string name;
  cv::Point from;
  cv::Point to;
};

const std::vector<Line> LINES = {
  {"horizontal", {20, 45}, {180, 45}},
  {"vertical", {45, 20}, {45, 180}},
  {"45 degrees", {80, 180}, {180, 80}},
  {"135 degrees", {80, 80}, {180, 180}}};

const std::vector<cv::Point> POINTS = {{30, 150}, {60, 170}, {150, 25}, {165, 60}};

// Absolute response to a mask. The scene goes to float, so that nothing saturates
cv::Mat respond(const cv::Mat & scene, const cv::Mat & mask)
{
  cv::Mat response;
  cv::filter2D(scene, response, CV_32F, mask);
  return cv::abs(response);
}

// Twice the size, with the pixels as they are. A single pixel is hard to
// see even so: the points are surrounded by a circle, which is only for the screen
cv::Mat makePanel(const cv::Mat & image, const std::string & text)
{
  constexpr int ZOOM = 2;
  cv::Mat panel;
  cv::resize(image, panel, cv::Size(), ZOOM, ZOOM, cv::INTER_NEAREST);
  cv::cvtColor(panel, panel, cv::COLOR_GRAY2BGR);
  for (const cv::Point & point : POINTS) {
    if (image.at<uchar>(point) > BACKGROUND) {
      cv::circle(panel, point * ZOOM, 9, cv::Scalar(0, 200, 255), 1, cv::LINE_AA);
    }
  }
  cv::putText(panel, text, cv::Point(8, 20), cv::FONT_HERSHEY_SIMPLEX, 0.5,
              cv::Scalar(0, 255, 0), 1, cv::LINE_AA);
  cv::rectangle(panel, cv::Rect(cv::Point(), panel.size()), cv::Scalar(90, 90, 90), 1);
  return panel;
}
}  // namespace

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h     |      | Show this help message}"
    "{point      | 1000 | Threshold for the point mask}"
    "{line       | 800  | Threshold for the line masks}");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }
  const double point_threshold = parser.get<double>("point");
  const double line_threshold = parser.get<double>("line");

  // Without this, a malformed value (--point=xyz) is reported by the parser
  // but the example carries on with the default, which is the hardest kind
  // of failure to diagnose. Note it validates values, not option names:
  // cv::CommandLineParser ignores an unknown option without complaining
  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  // ========================================
  // Scene: a line of one pixel per orientation and four isolated points
  // ========================================
  cv::Mat scene(SIDE, SIDE, CV_8U, cv::Scalar(BACKGROUND));
  for (const Line & line : LINES) {
    cv::line(scene, line.from, line.to, cv::Scalar(STROKE), 1);
  }
  for (const cv::Point & point : POINTS) {
    scene.at<uchar>(point) = STROKE;
  }

  // ========================================
  // Masks
  // ========================================
  const cv::Mat point_mask = (cv::Mat_<float>(3, 3) <<
    -1, -1, -1,
    -1, 8, -1,
    -1, -1, -1);

  // Each line mask has its 2s along the orientation it looks for
  const std::vector<cv::Mat> line_masks = {
    (cv::Mat_<float>(3, 3) << -1, -1, -1, 2, 2, 2, -1, -1, -1),
    (cv::Mat_<float>(3, 3) << -1, 2, -1, -1, 2, -1, -1, 2, -1),
    (cv::Mat_<float>(3, 3) << -1, -1, 2, -1, 2, -1, 2, -1, -1),
    (cv::Mat_<float>(3, 3) << 2, -1, -1, -1, 2, -1, -1, -1, 2)};

  // ========================================
  // What each mask answers on each structure
  // ========================================

  // One pixel is read in each line, a quarter of the way along it: far from its
  // ends and from the places where two lines cross
  std::vector<std::pair<std::string, cv::Point>> samples{{"point", POINTS[0]}};
  for (const Line & line : LINES) {
    samples.push_back({line.name, line.from + (line.to - line.from) / 4});
  }

  std::cout << "Absolute response of each mask (rows) on each structure (columns)" << std::endl;
  std::cout << cv::format("%-12s", "");
  for (const auto & [name, position] : samples) {
    std::cout << cv::format("%12s", name.c_str());
  }
  std::cout << std::endl;

  std::vector<cv::Mat> responses{respond(scene, point_mask)};
  for (const cv::Mat & mask : line_masks) {
    responses.push_back(respond(scene, mask));
  }
  for (size_t i = 0; i < responses.size(); ++i) {
    std::cout << cv::format("%-12s", samples[i].first.c_str());
    for (const auto & [name, position] : samples) {
      std::cout << cv::format("%12.0f", responses[i].at<float>(position));
    }
    std::cout << std::endl;
  }

  // ========================================
  // Thresholds
  // ========================================
  std::vector<cv::Mat> panels{makePanel(scene, "Scene")};
  for (size_t i = 0; i < responses.size(); ++i) {
    const double threshold = i == 0 ? point_threshold : line_threshold;
    const cv::Mat marked = responses[i] > threshold;
    std::cout << cv::format("Mask %-12s threshold %4.0f: %d pixels",
                            (samples[i].first + ",").c_str(), threshold,
                            cv::countNonZero(marked)) << std::endl;
    panels.push_back(makePanel(marked, samples[i].first));
  }
  // The same mask with the threshold below what a pixel of a line gives
  std::cout << cv::format("Mask point,       threshold %4.0f: %d pixels", line_threshold,
                          cv::countNonZero(responses[0] > line_threshold)) << std::endl;

  // ========================================
  // Visualization: the scene and the pixels each mask marks
  // ========================================
  cv::Mat top, bottom, grid;
  cv::hconcat(std::vector<cv::Mat>(panels.begin(), panels.begin() + 3), top);
  cv::hconcat(std::vector<cv::Mat>(panels.begin() + 3, panels.end()), bottom);
  cv::vconcat(top, bottom, grid);
  cv::imshow("Points and lines", grid);
  cv::waitKey(0);

  return EXIT_SUCCESS;
}
