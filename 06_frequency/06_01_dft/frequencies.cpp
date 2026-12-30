/**
 * @file frequencies.cpp
 * @brief Fourier Basis Wave Visualization
 * @author José Miguel Guerrero Hernández
 *
 * This example demonstrates:
 * - Generation of Fourier basis functions (sinusoidal waves)
 * - Visualization of frequency components
 *
 * The 2D Fourier basis function is:
 *   Z(x,y) = cos(2π(ux/W + vy/H))
 *
 * Where:
 * - u: horizontal oscillations (frequency in x direction)
 * - v: vertical oscillations (frequency in y direction)
 * - W, H: image dimensions (width = columns, height = rows),
 *          the same symbols the book uses
 */

#include <cstdlib>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <algorithm>
#include <iostream>
#include <cmath>

/**
 * @brief Generates a 2D Fourier basis wave for frequency (u, v)
 *
 * Creates a cosine wave pattern that represents one frequency component
 * of the 2D Fourier transform. This basis function oscillates:
 *   - 'u' times horizontally (across columns)
 *   - 'v' times vertically (across rows)
 *
 * Formula: Z(x,y) = cos(2π(ux/W + vy/H))
 *
 * @param u Horizontal frequency (number of complete cycles in x direction)
 * @param v Vertical frequency (number of complete cycles in y direction)
 * @param W Width of the generated pattern (number of columns)
 * @param H Height of the generated pattern (number of rows)
 * @return CV_32F matrix containing the basis wave with values in [-1, 1]
 */
cv::Mat basicWave(int u, int v, int W = 500, int H = 500)
{
  cv::Mat Z(H, W, CV_32F);

  // Generate 2D cosine wave pattern
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      // Calculate phase: 2π(ux/W + vy/H)
      // This creates u horizontal cycles and v vertical cycles
      double angle = 2.0 * CV_PI *
        (static_cast<double>(u) * x / W + static_cast<double>(v) * y / H);
      Z.at<float>(y, x) = static_cast<float>(std::cos(angle));
    }
  }

  return Z;
}

/**
 * @brief Computes the Discrete Fourier Transform of a grayscale image
 *
 * Performs the following steps:
 * 1. Pads the image to optimal size for FFT performance
 * 2. Converts to complex format (real + imaginary planes)
 * 3. Applies DFT to obtain frequency domain representation
 *
 * @param image Input grayscale image (CV_8U or CV_32F)
 * @return Complex DFT result (CV_32FC2) with real and imaginary components
 *         Size may be larger than input due to optimal padding
 */
cv::Mat computeDFT(const cv::Mat & image)
{
  // Pad to optimal size for DFT performance (powers of 2, 3, 5)
  cv::Mat padded;
  int optimal_rows = cv::getOptimalDFTSize(image.rows);
  int optimal_cols = cv::getOptimalDFTSize(image.cols);

  cv::copyMakeBorder(image, padded,
                     0, optimal_rows - image.rows,
                     0, optimal_cols - image.cols,
                     cv::BORDER_CONSTANT, cv::Scalar::all(0));

  // Create complex image with real and imaginary parts
  cv::Mat real_part;
  padded.convertTo(real_part, CV_32F);  // Real part = image data
  cv::Mat imaginary_part = cv::Mat::zeros(padded.size(), CV_32F);  // Imaginary part = 0

  cv::Mat planes[] = {real_part, imaginary_part};
  cv::Mat complex_image;
  cv::merge(planes, 2, complex_image);  // Merge into 2-channel complex matrix

  // Compute DFT
  cv::dft(complex_image, complex_image, cv::DFT_COMPLEX_OUTPUT);

  return complex_image;
}

/**
 * @brief Displays usage information
 */
void printHelp(char ** argv)
{
  std::cout << "\n"
            << "Fourier Basis Wave Visualization\n"
            << "=================================\n"
            << "Generates and displays Fourier basis functions.\n"
            << "Shows progressive image reconstruction from frequency components.\n\n"
            << "Usage modes:\n"
            << "  1) Single basis wave:  " << argv[0] << " --u=<u> --v=<v> [--size=N]\n"
            << "     - Displays only the basis wave for frequency (u, v)\n"
            << "     - Needs no image at all\n\n"
            << "  2) Image reconstruction: " << argv[0]
            << " [image_path] [--maxfreq=N] [--size=N]\n"
            << "     - Progressive reconstruction from frequency components\n"
            << "     - image_path: Image to decompose and reconstruct (default: starry_night.png)\n"
            << "     - maxfreq: Highest u and v added, with their negative ones\n"
            << "       (default: size / 2, the whole spectrum)\n"
            << "     - size: Side of the square the image is resized to (default: 64)\n\n"
            << "Formula: Z(x,y) = cos(2π(ux/W + vy/H))\n\n"
            << "Display (reconstruction mode):\n"
            << "  Left: Original image\n"
            << "  Center: Current basis wave\n"
            << "  Right: Progressive reconstruction (sum of basis * coefficients)\n\n"
            << "Controls:\n"
            << "  SPACE - Pause/Resume\n"
            << "  Q/ESC - Quit\n\n";
}

int main(int argc, char ** argv)
{
  // Command-line arguments; --help prints the usage, as in almost every other example.
  // The two modes are told apart by whether --u and --v are given, instead of
  // by sniffing whether the positional arguments look numeric
  cv::CommandLineParser parser(argc, argv,
    "{help h | | Show this help message}"
    "{@input | ../../data/starry_night.png | Image to decompose and reconstruct}"
    "{maxfreq | -1 | Highest u and v added, -1 for size / 2, the whole spectrum}"
    "{size | -1 | Side of the square images, -1 for 64 (256 for a single wave)}"
    "{u | -1 | Single basis wave mode: horizontal frequency, needs v as well}"
    "{v | -1 | Single basis wave mode: vertical frequency, needs u as well}");
  if (parser.has("help")) {
    printHelp(argv);
    return EXIT_SUCCESS;
  }

  cv::Mat reference_image;  // Resized image for reconstruction
  cv::Mat original_image;   // Original image before resizing
  int max_freq = parser.get<int>("maxfreq");
  const bool max_freq_given = (max_freq != -1);   // -1 is the parser default
  int size = parser.get<int>("size");
  const int single_u = parser.get<int>("u");
  const int single_v = parser.get<int>("v");

  if (!parser.check()) {
    parser.printErrors();
    return EXIT_FAILURE;
  }

  if ((single_u >= 0) != (single_v >= 0)) {
    std::cerr << "Error: --u and --v go together; give both or neither." << std::endl;
    return EXIT_FAILURE;
  }

  // Asking for one basis wave needs no image, so the image is only read in the
  // reconstruction mode. That is also where the size defaults come from
  const bool single_basis_mode = (single_u >= 0 && single_v >= 0);
  if (single_basis_mode) {
    if (size == -1) {
      size = 256;  // There is no image to take the size from
    }
    std::cout << "Single basis wave mode: u=" << single_u
              << ", v=" << single_v << ", size=" << size << "x" << size << std::endl;
  } else {
    const std::string filename = parser.get<std::string>("@input");
    original_image = cv::imread(cv::samples::findFile(filename, false), cv::IMREAD_GRAYSCALE);
    if (original_image.empty()) {
      std::cerr << "Error: Could not load image '" << filename << "'" << std::endl;
      return EXIT_FAILURE;
    }
    std::cout << "Reference image loaded: " << original_image.cols << "x"
              << original_image.rows << std::endl;

    if (size == -1) {
      size = 64;  // The reconstruction adds one frequency per frame
    }
  }

  // ============================================================================
  // MODE 1: Display single basis wave (no image required)
  // ============================================================================
  if (single_basis_mode) {
    std::cout << "\nGenerating basis wave Z(x,y) = cos(2π(" << single_u << "*x/" << size
              << " + " << single_v << "*y/" << size << "))" << std::endl;

    cv::Mat basis_wave = basicWave(single_u, single_v, size, size);

    // Display: [-1,1] -> [0,255], with a fixed scale. A MINMAX normalization
    // would paint the wave (0,0) black: it is 1 everywhere, so it must be white
    cv::Mat displayU8;
    basis_wave.convertTo(displayU8, CV_8U, 127.5, 127.5);

    std::string windowName = "Fourier Basis: u=" + std::to_string(single_u) +
      ", v=" + std::to_string(single_v);
    cv::namedWindow(windowName, cv::WINDOW_AUTOSIZE);
    cv::imshow(windowName, displayU8);

    std::cout << "Press any key to exit..." << std::endl;
    cv::waitKey(0);
    cv::destroyAllWindows();
    return EXIT_SUCCESS;
  }

  // Resize image to working size
  if (!original_image.empty()) {
    cv::resize(original_image, reference_image, cv::Size(size, size));
  }

  if (reference_image.empty()) {
    std::cerr << "Error: Image is required for reconstruction demo." << std::endl;
    std::cerr << "Usage: " << argv[0] << " [image_path] [--maxfreq=N] [--size=N]" << std::endl;
    return EXIT_FAILURE;
  }

  std::cout << "Basis wave size: " << size << "x" << size << std::endl;

  // ============================================================================
  // SECTION 2: Compute DFT of reference image
  // ============================================================================
  std::cout << "Computing DFT..." << std::endl;
  cv::Mat complex_dft = computeDFT(reference_image);
  std::cout << "DFT size: " << complex_dft.cols << "x" << complex_dft.rows << std::endl;

  // The highest frequency of a DFT of N samples is N / 2: from there on, each
  // coefficient is the conjugate of one already added (see Step 3)
  const int highest = std::max(complex_dft.rows, complex_dft.cols) / 2;
  if (!max_freq_given || max_freq > highest) {
    max_freq = highest;
  }
  std::cout << "Max frequency: " << max_freq << std::endl;

  // ============================================================================
  // SECTION 3: Progressive reconstruction animation loop
  // ============================================================================
  std::cout << "\nStarting animation loop..." << std::endl;
  std::cout << "Press SPACE to pause/resume, Q or ESC to quit" << std::endl;

  const std::string window_name = "Fourier Basis Reconstruction";
  cv::namedWindow(window_name, cv::WINDOW_AUTOSIZE);

  bool paused = false;
  int u = 0;
  int v = 0;

  // Partial DFT spectrum: accumulates frequencies progressively
  // Starts empty (all zeros), one frequency added per iteration
  cv::Mat partial_dft = cv::Mat::zeros(complex_dft.size(), CV_32FC2);

  while (true) {
    if (!paused) {
      // --- Step 1: Generate basis wave for current frequency (u,v) ---
      cv::Mat basis_wave = basicWave(u, v, size, size);

      // --- Step 2: Get DFT coefficient at this frequency ---
      int dft_u = u;
      int dft_v = v;

      // Validate frequency is within DFT bounds (may differ from max_freq)
      if (dft_u >= complex_dft.cols || dft_v >= complex_dft.rows) {
        // Out of bounds - skip to next frequency
        v++;
        if (v > max_freq) {
          v = 0;
          u++;
        }
        continue;
      }

      // Extract complex coefficient: F(u,v) = real + i*imag
      cv::Vec2f coefficient = complex_dft.at<cv::Vec2f>(dft_v, dft_u);
      float real_part = coefficient[0];
      float imag_part = coefficient[1];
      float magnitude = std::sqrt(real_part * real_part + imag_part * imag_part);

      // --- Step 3: Add frequency to partial spectrum ---
      partial_dft.at<cv::Vec2f>(dft_v, dft_u) = coefficient;

      // For real-valued images, the DFT has conjugate symmetry:
      // F(W-u, H-v) = conjugate(F(u,v))
      // Each frequency goes in with its pair, or the inverse would not be real
      const int cols = complex_dft.cols;
      const int rows = complex_dft.rows;
      partial_dft.at<cv::Vec2f>((rows - v) % rows, (cols - u) % cols) =
        cv::Vec2f(real_part, -imag_part);

      // The scan only visits u, v >= 0. The waves that lean the other way are
      // the ones at (u, H-v), and they need their own pair, (W-u, v)
      if (u > 0 && v > 0) {
        const cv::Vec2f mirrored = complex_dft.at<cv::Vec2f>(rows - v, u);
        partial_dft.at<cv::Vec2f>(rows - v, u) = mirrored;
        partial_dft.at<cv::Vec2f>(v, cols - u) = cv::Vec2f(mirrored[0], -mirrored[1]);
      }

      // --- Step 4: Inverse DFT to reconstruct image from partial spectrum ---
      // DFT_SCALE: normalize by 1/N (required for proper amplitude)
      // DFT_REAL_OUTPUT: output only real part (imaginary should be ~0)
      cv::Mat reconstructed_complex;
      cv::idft(partial_dft, reconstructed_complex, cv::DFT_SCALE | cv::DFT_REAL_OUTPUT);

      // Extract real channel (imaginary part is negligible for real images)
      cv::Mat reconstruction;
      if (reconstructed_complex.channels() == 2) {
        cv::Mat planes[2];
        cv::split(reconstructed_complex, planes);
        reconstruction = planes[0];  // Real part only
      } else {
        reconstruction = reconstructed_complex;  // Already real
      }

      // Remove padding: crop back to working size
      reconstruction = reconstruction(cv::Rect(0, 0, size, size));

      // --- Step 5: Prepare images for display ---

      // Basis wave: from [-1,1] to [0,255], always with the same scale
      cv::Mat basis_u8;
      basis_wave.convertTo(basis_u8, CV_8U, 127.5, 127.5);

      // Reconstruction: convert to 8-bit and clamp to valid range
      cv::Mat reconstruction_u8;
      reconstruction.convertTo(reconstruction_u8, CV_8U);
      reconstruction_u8 = cv::max(0, cv::min(255, reconstruction_u8));

      // Create 3-panel display: [Original | Basis | Reconstruction]
      cv::Mat combined;
      cv::hconcat(reference_image, basis_u8, combined);
      cv::hconcat(combined, reconstruction_u8, combined);

      // The panels are small, so they are enlarged for the screen without
      // interpolating, by the same whole factor
      const int zoom = std::max(1, 320 / size);
      cv::resize(combined, combined, cv::Size(), zoom, zoom, cv::INTER_NEAREST);

      // Build informative window title showing current state
      int total_freqs = (u * (max_freq + 1)) + v + 1;  // Number of frequencies processed
      int max_total_freqs = (max_freq + 1) * (max_freq + 1);  // Total frequencies to process
      std::string window_title = "Fourier: u=" + std::to_string(u) +
        ", v=" + std::to_string(v) +
        " (" + std::to_string(total_freqs) + "/" + std::to_string(max_total_freqs) + ")" +
        " | Mag=" + std::to_string(static_cast<int>(magnitude)) +
        " | Original - Basis - Reconstruction";

      cv::setWindowTitle(window_name, window_title);
      cv::imshow(window_name, combined);

      // --- Step 6: Move to next frequency ---
      // Scan order: increment v first (vertical), then u (horizontal)
      // Pattern: (0,0), (0,1), (0,2), ..., (0,max_freq), (1,0), (1,1), ...
      v++;
      if (v > max_freq) {
        v = 0;  // Reset v, move to next u
        u++;
        if (u > max_freq) {
          // All frequencies processed - reconstruction complete!
          std::cout << "\nReached maximum frequency (" << max_freq << "," << max_freq << ")" <<
            std::endl;
          std::cout << "Reconstruction complete. Press any key to exit..." << std::endl;
          paused = true;  // Pause to show final result
        }
      }
    }

    // Keyboard controls
    int key = cv::waitKey(paused ? 0 : 10);  // 10ms between frames when running
    if (key == 27 || key == 'q' || key == 'Q') {  // ESC or Q
      break;
    } else if (key == ' ') {  // SPACE
      paused = !paused;
      std::cout << (paused ? "Paused" : "Resumed") << " at u=" << u << ", v=" << v << std::endl;
    } else if (paused && u > max_freq) {
      // Any other key when paused at the end - exit
      break;
    }
  }

  cv::destroyAllWindows();
  return EXIT_SUCCESS;
}
