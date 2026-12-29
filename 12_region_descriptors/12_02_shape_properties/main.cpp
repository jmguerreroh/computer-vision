/**
 * @file main.cpp
 * @brief Metric and topological properties of a region
 * @author José Miguel Guerrero Hernández
 * @note This example draws five pieces and measures them with the properties of
 *       the book, from the definitions:
 *         1. Size and outline: pixels, perimeter, circularity
 *         2. Equivalent ellipse: elongation and orientation, from the sums of
 *            the coordinates of the pixels
 *         3. Topology: holes and Euler number
 *       No property tells all the pieces apart. The disk and the washer have the
 *       same outline, and the two ellipses are the same one, turned.
 *       cv::moments gives the sums of step 2 in one call: it comes later, in
 *       12_04
 *
 * Usage: ./12_02_shape_properties
 *        ./12_02_shape_properties --help
 */

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

namespace Config
{
constexpr int SIDE = 361;           // side of the canvas of each piece, px
constexpr int CENTER = SIDE / 2;    // odd side, so that there is a central pixel
// Below this elongation the two axes measure nearly the same, and the angle is
// decided by the noise of the grid
constexpr double MIN_ELONGATION = 1.2;
}  // namespace Config

/** @brief A piece and everything the example measures on it */
struct Piece
{
  std::string name;
  cv::Mat mask;                     // the region, 255 on 0, CV_8U
  int pixels = 0;
  double perimeter = 0.0, circularity = 0.0;
  cv::Point2d centroid;
  double major = 0.0, minor = 0.0;  // axes of the equivalent ellipse, px
  double orientation = 0.0;         // degrees in [0, 180)
  int holes = 0, euler = 0;

  double elongation() const {return major / minor;}
};

/** @brief Draws the five pieces, each one on its own canvas */
std::vector<Piece> drawPieces()
{
  const std::vector<std::string> names = {
    "disk", "washer", "ellipse 25", "ellipse 115", "plate"};
  std::vector<Piece> pieces;
  for (const std::string & name : names) {
    Piece piece;
    piece.name = name;
    piece.mask = cv::Mat::zeros(Config::SIDE, Config::SIDE, CV_8U);
    pieces.push_back(piece);
  }
  const cv::Point center(Config::CENTER, Config::CENTER);

  cv::circle(pieces[0].mask, center, 92, 255, cv::FILLED);

  // Same outer circle as the disk
  cv::circle(pieces[1].mask, center, 92, 255, cv::FILLED);
  cv::circle(pieces[1].mask, center, 40, 0, cv::FILLED);

  // cv::ellipse takes the semiaxes, and measures the angle as this example does:
  // y points down, so it grows clockwise on the screen
  cv::ellipse(pieces[2].mask, center, cv::Size(170, 45), 25, 0, 360, 255, cv::FILLED);
  cv::ellipse(pieces[3].mask, center, cv::Size(170, 45), 115, 0, 360, 255, cv::FILLED);

  const cv::Point corner(130, 65), hole(75, 0);
  cv::rectangle(pieces[4].mask, center - corner, center + corner, 255, cv::FILLED);
  cv::circle(pieces[4].mask, center - hole, 25, 0, cv::FILLED);
  cv::circle(pieces[4].mask, center + hole, 25, 0, cv::FILLED);
  return pieces;
}

/**
 * @brief Properties read from the contours: perimeter, circularity, holes, Euler
 *
 * cv::findContours takes the object with 8 neighbors and the background with 4,
 * one of the two pairs that do not contradict each other. With RETR_CCOMP it
 * arranges the contours in two levels: the outer ones, one per component, and
 * those of the holes. Their counts are the two terms of the Euler number.
 */
void measureContours(Piece & piece)
{
  std::vector<std::vector<cv::Point>> contours;
  std::vector<cv::Vec4i> hierarchy;
  cv::findContours(piece.mask, contours, hierarchy, cv::RETR_CCOMP, cv::CHAIN_APPROX_NONE);

  int components = 0;
  for (std::size_t i = 0; i < contours.size(); ++i) {
    // hierarchy[i][3] is the contour that encloses this one, -1 if there is none
    if (hierarchy[i][3] >= 0) {
      ++piece.holes;
      continue;
    }
    ++components;
    // Each piece is a single component, so this runs once. The area of the
    // circularity is the one of cv::contourArea, the polygon through the centers
    // of the outer pixels: it does not see the holes, and that is why the disk
    // and the washer get the same value. With the number of pixels they would not
    piece.perimeter = cv::arcLength(contours[i], true);
    piece.circularity = 4.0 * CV_PI * cv::contourArea(contours[i]) /
      (piece.perimeter * piece.perimeter);
  }
  piece.euler = components - piece.holes;
}

/**
 * @brief Centroid, axes and orientation, from the sums over the pixels
 *
 * The three central sums Mxx, Myy and Mxy form the inertia matrix. Its
 * eigenvectors are the principal axes, and its eigenvalues tell how much the
 * pixels spread along each one.
 */
void measureAxes(Piece & piece)
{
  double sx = 0.0, sy = 0.0, sxx = 0.0, syy = 0.0, sxy = 0.0;
  for (int y = 0; y < piece.mask.rows; ++y) {
    for (int x = 0; x < piece.mask.cols; ++x) {
      if (piece.mask.at<uchar>(y, x) == 0) {
        continue;
      }
      ++piece.pixels;
      sx += x;
      sy += y;
      sxx += x * x;
      syy += y * y;
      sxy += x * y;
    }
  }
  const double area = piece.pixels;
  piece.centroid = cv::Point2d(sx / area, sy / area);

  // Central sums: the part due to the position of the piece is subtracted
  const double mxx = sxx - sx * sx / area;
  const double myy = syy - sy * sy / area;
  const double mxy = sxy - sx * sy / area;

  // Eigenvalues of the 2x2 inertia matrix. An ellipse with these eigenvalues has
  // axes of length 4 * sqrt(eigenvalue / area)
  const double mean = (mxx + myy) / 2.0;
  const double spread = std::sqrt((mxx - myy) * (mxx - myy) / 4.0 + mxy * mxy);
  piece.major = 4.0 * std::sqrt((mean + spread) / area);
  piece.minor = 4.0 * std::sqrt((mean - spread) / area);

  // Angle of the major axis. An axis has no direction, so phi and phi + 180 are
  // the same one, and it is given in [0, 180)
  piece.orientation = 0.5 * std::atan2(2.0 * mxy, mxx - myy) * 180.0 / CV_PI;
  if (piece.orientation < 0.0) {
    piece.orientation += 180.0;
  }
}

/** @brief The piece in gray with its axes: the major one in red, the minor in green */
cv::Mat drawAxes(const Piece & piece)
{
  cv::Mat panel;
  cv::cvtColor(piece.mask * 0.6, panel, cv::COLOR_GRAY2BGR);

  const auto draw_axis = [&](double degrees, double length, const cv::Scalar & color) {
      const double angle = degrees * CV_PI / 180.0;
      const cv::Point2d half(length / 2.0 * std::cos(angle), length / 2.0 * std::sin(angle));
      cv::line(panel, piece.centroid - half, piece.centroid + half, color, 2, cv::LINE_AA);
    };
  // Without a preferred direction there are no axes to draw
  if (piece.elongation() >= Config::MIN_ELONGATION) {
    draw_axis(piece.orientation, piece.major, cv::Scalar(0, 0, 255));
    draw_axis(piece.orientation + 90.0, piece.minor, cv::Scalar(0, 200, 0));
  }
  cv::circle(panel, piece.centroid, 4, cv::Scalar(0, 255, 255), cv::FILLED, cv::LINE_AA);
  cv::putText(panel, piece.name, cv::Point(10, 24), cv::FONT_HERSHEY_SIMPLEX, 0.7,
    cv::Scalar(255, 255, 255), 1, cv::LINE_AA);
  cv::rectangle(panel, cv::Rect(0, 0, panel.cols, panel.rows), cv::Scalar(90, 90, 90));
  return panel;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv, "{help h | | Show this help message}");
  parser.about("Metric and topological properties of a region (chapter 12)");
  if (parser.has("help")) {
    parser.printMessage();
    return EXIT_SUCCESS;
  }

  std::vector<Piece> pieces = drawPieces();

  std::cout << "              pixels  perimeter  circularity  elongation  orientation"
            << "  holes  Euler" << std::endl;
  std::cout << std::fixed;
  for (Piece & piece : pieces) {
    measureAxes(piece);
    measureContours(piece);

    std::cout << "  " << std::left << std::setw(11) << piece.name << std::right
              << std::setw(7) << piece.pixels
              << std::setprecision(1) << std::setw(11) << piece.perimeter
              << std::setprecision(3) << std::setw(13) << piece.circularity
              << std::setprecision(2) << std::setw(12) << piece.elongation();
    if (piece.elongation() < Config::MIN_ELONGATION) {
      std::cout << std::setw(13) << "-";
    } else {
      std::cout << std::setprecision(1) << std::setw(13) << piece.orientation;
    }
    std::cout << std::setw(7) << piece.holes << std::setw(7) << piece.euler << std::endl;
  }

  // Two rows of three: the sixth cell holds the key to the colors
  cv::Mat key = cv::Mat::zeros(Config::SIDE, Config::SIDE, CV_8UC3);
  const auto write = [&key](const std::string & text, int y, const cv::Scalar & color) {
      cv::putText(key, text, cv::Point(60, y), cv::FONT_HERSHEY_SIMPLEX, 0.7, color, 1,
      cv::LINE_AA);
    };
  write("major axis", 150, cv::Scalar(0, 0, 255));
  write("minor axis", 185, cv::Scalar(0, 200, 0));
  write("centroid", 220, cv::Scalar(0, 255, 255));

  cv::Mat top, bottom, board;
  cv::hconcat(std::vector<cv::Mat>{drawAxes(pieces[0]), drawAxes(pieces[1]), key}, top);
  cv::hconcat(std::vector<cv::Mat>{
      drawAxes(pieces[2]), drawAxes(pieces[3]), drawAxes(pieces[4])}, bottom);
  cv::vconcat(top, bottom, board);
  cv::imshow("Shape properties", board);

  std::cout << "\nPress any key to exit..." << std::endl;
  cv::waitKey(0);
  return EXIT_SUCCESS;
}
