/**
 * @file main.cpp
 * @brief Demonstrates how to save a point cloud as a PCD file, read it back and walk through it
 * @author José Miguel Guerrero Hernández
 *
 * This example shows:
 * - Creating a pcl::PointCloud with random XYZ points
 * - Saving it to PCD (Point Cloud Data) format and loading it with pcl::io::loadPCDFile()
 * - Iterating through point cloud data (range-based for, iterators and indices)
 *
 * PCD File Format Fields:
 * - VERSION:   PCD file version
 * - FIELDS:    Name of each dimension (x, y, z, rgb, normal_x, etc.)
 * - SIZE:      Size of each dimension in bytes
 * - TYPE:      Type of each dimension (I=signed, U=unsigned, F=float)
 * - COUNT:     Number of elements per dimension (1 for xyz, 308 for VFH)
 * - WIDTH:     Number of points per row (total points if unorganized)
 * - HEIGHT:    Number of rows (1 if unorganized point cloud)
 * - VIEWPOINT: Acquisition viewpoint (tx ty tz qw qx qy qz)
 * - POINTS:    Total number of points
 * - DATA:      Data type (ascii or binary)
 *
 * @see https://pointclouds.org/documentation/tutorials/pcd_file_format.html
 *
 * Usage: ./15_07_pcl_io [output.pcd]
 *        ./15_07_pcl_io -r cloud.pcd    (only reads that file)
 * Output: random_points.pcd in the pcl_data folder. That file is under version
 *         control, and running this example rewrites it byte for byte, because
 *         its generator is seeded
 */

#include <cstdlib>
#include <iostream>
#include <random>
#include <string>

#include <pcl/console/parse.h>
#include <pcl/io/pcd_io.h>
#include <pcl/point_types.h>

/**
 * @brief Creates a cloud of five pseudo-random points and saves it as an ASCII PCD
 * @param output_file Path of the file to write
 */
void writeCloud(const std::string & output_file)
{
  // Create point cloud object
  // pcl::PointXYZ contains only x, y, z coordinates (no color/intensity)
  pcl::PointCloud<pcl::PointXYZ> cloud;

  // Configure point cloud structure
  constexpr int NUM_POINTS = 5;
  cloud.width = NUM_POINTS;     // Number of points (unorganized cloud)
  cloud.height = 1;             // Height=1 means unorganized (no grid structure)
  cloud.is_dense = false;       // May contain NaN/Inf values
  cloud.points.resize(cloud.width * cloud.height);

  // Fill with pseudo-random points in range [0, 1024).
  // std::mt19937 with a fixed seed is used instead of rand() on purpose: the
  // generator is specified by the standard, so every machine produces the same
  // five points and therefore the same file
  std::mt19937 generator(42);
  const auto sample = [&generator]() {
      return 1024.0f * (generator() / static_cast<float>(std::mt19937::max()) );
    };
  for (auto & point : cloud) {
    point.x = sample();
    point.y = sample();
    point.z = sample();
  }

  // Save to PCD file (ASCII format for human readability)
  // Other options: savePCDFileBinary() for smaller files
  //                savePCDFileBinaryCompressed() for smallest files
  pcl::io::savePCDFileASCII(output_file, cloud);
  std::cout << "Saved " << cloud.size() << " points to " << output_file << std::endl;
}

/**
 * @brief Loads a PCD file and displays its contents
 * @param input_file Path of the file to read
 * @return false if the file cannot be read
 */
bool readCloud(const std::string & input_file)
{
  // Create point cloud pointer
  // Ptr is a shared pointer (std::shared_ptr in modern PCL) providing
  // automatic memory management; most PCL APIs take clouds by Ptr
  pcl::PointCloud<pcl::PointXYZ>::Ptr cloud(new pcl::PointCloud<pcl::PointXYZ>);

  // Load PCD file
  // loadPCDFile() returns -1 on error, 0 on success
  // Other options: loadPCDFile() with Eigen::Vector4f for sensor origin
  if (pcl::io::loadPCDFile<pcl::PointXYZ>(input_file, *cloud) == -1) {
    PCL_ERROR("Couldn't read file %s\n", input_file.c_str());
    return false;
  }

  // Display point cloud info
  std::cout << "Loaded " << cloud->size() << " points from " << input_file << std::endl;
  std::cout << "  Width:    " << cloud->width << std::endl;
  std::cout << "  Height:   " << cloud->height << std::endl;
  std::cout << "  Is dense: " << (cloud->is_dense ? "yes" : "no") << std::endl;

  // Method 1: Range-based for loop (C++11, recommended)
  std::cout << "\n=== Range-based for loop ===" << std::endl;
  for (const auto & point : *cloud) {
    std::cout << "  (" << point.x << ", " << point.y << ", " << point.z << ")" << std::endl;
  }

  // Method 2: Iterator-based loop (traditional)
  std::cout << "\n=== Iterator-based loop ===" << std::endl;
  for (auto it = cloud->cbegin(); it != cloud->cend(); ++it) {
    std::cout << "  (" << it->x << ", " << it->y << ", " << it->z << ")" << std::endl;
  }

  // Method 3: Index-based access
  std::cout << "\n=== Index-based access ===" << std::endl;
  for (size_t i = 0; i < cloud->size(); ++i) {
    const auto & point = cloud->points[i];
    std::cout << "  [" << i << "] (" << point.x << ", " << point.y << ", " << point.z << ")" <<
      std::endl;
  }
  return true;
}

int main(int argc, char ** argv)
{
  // Command-line arguments; -h prints the usage. This is a PCL program, so
  // it uses PCL's own argument parser instead of cv::CommandLineParser
  if (pcl::console::find_switch(argc, argv, "-h") ||
    pcl::console::find_switch(argc, argv, "--help"))
  {
    std::cout << "Usage: " << argv[0] << " [output.pcd]     write five points, read them back\n"
              << "       " << argv[0] << " -r cloud.pcd     only read that file" << std::endl;
    return EXIT_SUCCESS;
  }

  // With -r nothing is written, so a cloud of yours is safe
  std::string file;
  if (pcl::console::parse_argument(argc, argv, "-r", file) == -1) {
    file = argc > 1 ? argv[1] : "../../data/pcl_data/random_points.pcd";
    if (file[0] == '-') {
      std::cerr << "Unknown option " << file << "; see --help" << std::endl;
      return EXIT_FAILURE;
    }
    writeCloud(file);
    std::cout << std::endl;
  }

  return readCloud(file) ? EXIT_SUCCESS : EXIT_FAILURE;
}
