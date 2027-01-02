/**
 * @file main.cpp
 * @brief Color spaces conversion in OpenCV
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - How to convert between different color spaces using cvtColor()
 * - BGR, HSV, LAB, YCrCb, and Grayscale color spaces
 *
 * @note Color Spaces in OpenCV:
 *       - BGR: Blue, Green, Red (default in OpenCV, not RGB!)
 *       - HSV: Hue, Saturation, Value (useful for color-based segmentation)
 *       - LAB: Lightness, A (green-red), B (blue-yellow) - perceptually uniform
 *       - YCrCb: Luminance (Y), Chrominance Red (Cr), Chrominance Blue (Cb)
 *       - Grayscale: Single channel intensity
 */

#include <cstdlib>
#include <string>
#include <vector>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <iostream>

int main(int argc, char ** argv)
{
  // Load the image
  // Command-line arguments; --help prints the usage
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/color_wheel_rgb.png | Input file}");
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

  // Load image in BGR color format (default)
  cv::Mat image;
  image = cv::imread(cv::samples::findFile(image_path, false), cv::IMREAD_COLOR);

  // Verify that the image was loaded successfully
  // An empty image indicates an error (file not found, invalid format, etc.)
  if (image.empty()) {
    std::cerr << "Error: Could not load image from: "
              << image_path << std::endl;
    std::cerr << "Please verify the file exists and the path is correct." << std::endl;
    return EXIT_FAILURE;
  }

  std::cout << "Image loaded: " << image.cols << "x" << image.rows << " pixels" << std::endl;
  std::cout << "Original color space: BGR (3 channels)" << std::endl;

  // Convert to different color spaces
  //
  // cvtColor() converts an image from one color space to another.
  // Syntax: cvtColor(input, output, conversion_code)

  // BGR to Grayscale
  // Grayscale uses a weighted sum: Y = 0.299*R + 0.587*G + 0.114*B
  cv::Mat grayscale;
  cv::cvtColor(image, grayscale, cv::COLOR_BGR2GRAY);

  // BGR to HSV
  // HSV is useful for color detection/segmentation:
  //   H (Hue): 0-179 (color type: 0=red, 60=green, 120=blue)
  //   S (Saturation): 0-255 (color purity)
  //   V (Value): 0-255 (brightness)
  cv::Mat hsv;
  cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

  // BGR to LAB
  // LAB is perceptually uniform (distances correlate with human perception):
  //   L (Lightness): 0-100
  //   A: Green (-) to Red (+)
  //   B: Blue (-) to Yellow (+)
  // To fit them in 8 bits, OpenCV stores L * 255 / 100, A + 128 and B + 128,
  // so a neutral gray has A = B = 128, not 0
  cv::Mat lab;
  cv::cvtColor(image, lab, cv::COLOR_BGR2Lab);

  // BGR to YCrCb
  // Used in video compression (JPEG, MPEG):
  //   Y (Luma): Brightness information
  //   Cr: Red chrominance component
  //   Cb: Blue chrominance component
  cv::Mat ycrcb;
  cv::cvtColor(image, ycrcb, cv::COLOR_BGR2YCrCb);

  // Display all color spaces
  //
  // IMPORTANT: imshow() always interprets a 3-channel image as BGR.
  // When we display 'hsv' directly we are NOT seeing "HSV colors": the H,
  // S and V values are being reinterpreted as blue, green and red. That is
  // why these windows look strange -- and why the per-channel visualization
  // below is the meaningful way to inspect a converted color space.
  cv::imshow("Original (BGR)", image);
  cv::imshow("Grayscale", grayscale);
  cv::imshow("HSV", hsv);
  cv::imshow("LAB", lab);
  cv::imshow("YCrCb", ycrcb);

  // Split and display HSV channels
  //
  // Visualizing individual channels helps understand each color space.
  std::vector<cv::Mat> hsv_channels;
  cv::split(hsv, hsv_channels);

  cv::imshow("HSV - Hue", hsv_channels[0]);
  cv::imshow("HSV - Saturation", hsv_channels[1]);
  cv::imshow("HSV - Value", hsv_channels[2]);

  // Demonstrate reverse conversion
  //
  // You can convert back to BGR for display or further processing.
  cv::Mat bgr_from_hsv;
  cv::cvtColor(hsv, bgr_from_hsv, cv::COLOR_HSV2BGR);
  cv::imshow("BGR (converted back from HSV)", bgr_from_hsv);

  std::cout << "\nDisplaying:" << std::endl;
  std::cout << "  - Original BGR image" << std::endl;
  std::cout << "  - Grayscale conversion" << std::endl;
  std::cout << "  - HSV color space (+ individual H, S, V channels)" << std::endl;
  std::cout << "  - LAB color space" << std::endl;
  std::cout << "  - YCrCb color space" << std::endl;
  std::cout << "  - BGR reconstructed from HSV" << std::endl;
  std::cout << "\nPress any key to exit..." << std::endl;

  cv::waitKey(0);
  return EXIT_SUCCESS;
}
