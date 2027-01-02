/**
 * @file main.cpp
 * @brief RANSAC (Random Sample Consensus) model fitting demonstration
 * @author José Miguel Guerrero Hernández
 *
 * This example shows:
 * - Generating synthetic point clouds with plane and sphere models
 * - Adding outlier noise to simulate real-world data
 * - Applying RANSAC algorithm for robust model fitting
 * - Extracting inliers that conform to the detected model
 * - Visualizing original point cloud vs. fitted model points
 * - Comparing plane and sphere model detection
 *
 * RANSAC Models:
 * - Plane Model:  Points following equation: z = -(x + y)
 * - Sphere Model: Points on unit sphere: x² + y² + z² = 1
 * - Outliers:     Random points added (50% for the plane, 20% for the sphere)
 *
 * RANSAC Parameters:
 * - Distance Threshold: 0.01 units (maximum point-to-model distance)
 * - Sample Size: Minimum points to define model (3 for plane, 4 for sphere)
 * - Iterations: Automatic based on probability of success
 *
 * @see https://pointclouds.org/documentation/tutorials/random_sample_consensus.html
 *
 * Usage: ./15_11_pcl_ransac_model_fitting [option]
 * Options:
 *   (none)  - Show generated plane points
 *   -f      - Fit plane with RANSAC and show inliers
 *   -s      - Show generated sphere points
 *   -sf     - Fit sphere with RANSAC and show inliers
 *   -h      - Show help
 * Output: the model RANSAC finds next to the true one, on the console, and a 3D
 *         visualization of the point cloud (all points or inliers only)
 */

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include <pcl/console/parse.h>
#include <pcl/filters/extract_indices.h>
#include <pcl/io/pcd_io.h>
#include <pcl/point_types.h>
#include <pcl/sample_consensus/ransac.h>
#include <pcl/sample_consensus/sac_model_plane.h>
#include <pcl/sample_consensus/sac_model_sphere.h>
#include <pcl/visualization/pcl_visualizer.h>

// Largest distance to the model of the points RANSAC accepts
constexpr double DISTANCE_THRESHOLD = 0.01;

/**
 * @brief Creates a simple 3D visualizer to display point clouds
 * @param cloud Point cloud to visualize (constant pointer)
 * @return Shared pointer to the created visualizer object
 *
 * This function initializes a PCL visualizer with basic configuration:
 * - Black background for better contrast
 * - Adjusted point size for clear visualization
 * - Default camera parameters
 */
pcl::visualization::PCLVisualizer::Ptr simpleVis(pcl::PointCloud<pcl::PointXYZ>::ConstPtr cloud)
{
  // Create 3D visualizer with titled window
  pcl::visualization::PCLVisualizer::Ptr viewer(new pcl::visualization::PCLVisualizer("3D Viewer"));

  // Set black background for better visual contrast
  viewer->setBackgroundColor(0, 0, 0);

  // Add point cloud to visualizer with unique identifier
  viewer->addPointCloud<pcl::PointXYZ>(cloud, "sample cloud");

  // Configure point size to improve visualization
  viewer->setPointCloudRenderingProperties(
    pcl::visualization::PCL_VISUALIZER_POINT_SIZE, 3,
    "sample cloud");

  // Optional: add coordinate system for spatial reference
  //viewer->addCoordinateSystem(1.0, "global");

  // Initialize camera position and orientation
  viewer->initCameraParameters();

  // Set camera position further away for better initial view
  viewer->setCameraPosition(0, 0, -5,    // Camera position: 5 units back on negative z-axis
                            0, 0, 0,     // Focal point: looking at origin (0, 0, 0)
                            0, -1, 0);   // Up direction: negative y-axis

  return viewer;
}

/**
 * @brief Displays program help with all available options
 *
 * Prints information about command line options:
 * - Generation of synthetic models (plane or sphere)
 * - Application of RANSAC for robust model fitting
 * - Visualization of original points vs fitted points (inliers)
 */
void printHelp()
{
  std::cout << std::endl;
  std::cout << "**********************************************" << std::endl;
  std::cout << "*                                            *" << std::endl;
  std::cout << "*                    RANSAC                  *" << std::endl;
  std::cout << "*                                            *" << std::endl;
  std::cout << "**********************************************" << std::endl << std::endl;
  std::cout << "Options:" << std::endl;
  std::cout << "     (none)                  Show points generated to fit a plane." << std::endl;
  std::cout << "     -f:                     Compute RANSAC to fit a plane." << std::endl;
  std::cout << "     -s:                     Show points generated to fit a sphere." << std::endl;
  std::cout << "     -sf:                    Compute RANSAC to fit a sphere." << std::endl;
}

/**
 * @brief Prints the model found by RANSAC, next to the one that generated the points
 * @param model Coefficients of a sphere (center and radius) or a plane (a, b, c, d)
 * @param sphere Whether the model is a sphere
 * @param true_known False if the points were generated on the other shape
 *
 * Spheres and planes both have four coefficients
 */
void printModel(Eigen::VectorXf model, bool sphere, bool true_known)
{
  // (a, b, c, d) and its opposite are the same plane, and RANSAC returns either
  // of them. The one whose normal points like that of x + y + z = 0 is printed
  if (!sphere && model[0] + model[1] + model[2] < 0) {
    model = -model;
  }
  const char * format = sphere ?
    "  %-7s center (%.3f, %.3f, %.3f), radius %.3f\n" :
    "  %-7s normal (%.3f, %.3f, %.3f), d = %.3f\n";
  const auto print = [&](const char * name, const Eigen::Vector4f & values) {
      // Rounded first, so that -0.00001 is not printed as -0.000
      double shown[4];
      for (int i = 0; i < 4; ++i) {
        shown[i] = std::round(values[i] * 1000.0) / 1000.0 + 0.0;
      }
      std::printf(format, name, shown[0], shown[1], shown[2], shown[3]);
    };
  if (true_known) {
    const float n = 1.0f / std::sqrt(3.0f);
    print("True:", sphere ? Eigen::Vector4f(0, 0, 0, 1) : Eigen::Vector4f(n, n, n, 0));
  }
  print("RANSAC:", model.head<4>());
  std::fflush(stdout);
}

int main(int argc, char ** argv)
{
  // Show help if -h option is specified
  if (pcl::console::find_switch(argc, argv, "-h") ||
    pcl::console::find_switch(argc, argv, "--help"))
  {
    printHelp();
    exit(0);
  }
  // PCL's parser does not complain about what it does not know: a mistyped
  // option would show the plain points without a word
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg != "-f" && arg != "-s" && arg != "-sf") {
      std::cerr << "Unknown option " << arg << std::endl;
      printHelp();
      return EXIT_FAILURE;
    }
  }

  // Initialize point clouds:
  // - cloud: will contain synthetically generated points (inliers + outliers)
  // - final: will contain only inlier points detected by RANSAC
  pcl::PointCloud<pcl::PointXYZ>::Ptr cloud(new pcl::PointCloud<pcl::PointXYZ>);
  pcl::PointCloud<pcl::PointXYZ>::Ptr final (new pcl::PointCloud<pcl::PointXYZ>);

  // Configure point cloud structure
  cloud->width = 500;           // 500 points in total
  cloud->height = 1;            // Unorganized cloud (one-dimensional)
  cloud->is_dense = false;      // May contain invalid values (NaN/Inf)
  cloud->points.resize(cloud->width * cloud->height);

  // The points of the sphere are generated with -s and -sf; those of the plane, otherwise
  const bool sphere = pcl::console::find_argument(argc, argv, "-s") >= 0 ||
    pcl::console::find_argument(argc, argv, "-sf") >= 0;
  std::vector<bool> on_model(cloud->size());   // false for the outliers

  // Generate synthetic points according to selected model
  for (int i = 0; i < static_cast<int>(cloud->size()); ++i) {
    // Create sphere model if -s or -sf was specified
    if (sphere) {
      on_model[i] = i % 5 != 0;

      // Random x, y in [-1, 1), inside the unit disc so that the sphere
      // of radius 1 has a real z for them
      do {
        (*cloud)[i].x = 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;
        (*cloud)[i].y = 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;
      } while ((*cloud)[i].x * (*cloud)[i].x + (*cloud)[i].y * (*cloud)[i].y > 1.0);

      // Every 5th point (20%) is an outlier with random z coordinate
      if (i % 5 == 0) {
        (*cloud)[i].z = 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;
      }
      // Even points: upper hemisphere of sphere (positive z)
      else if (i % 2 == 0) {
        (*cloud)[i].z = sqrt(
          1 - ((*cloud)[i].x * (*cloud)[i].x) -
          ((*cloud)[i].y * (*cloud)[i].y));
      }
      // Odd points: lower hemisphere of sphere (negative z)
      else {
        (*cloud)[i].z = -sqrt(
          1 - ((*cloud)[i].x * (*cloud)[i].x) -
          ((*cloud)[i].y * (*cloud)[i].y));
      }
    }
    // Create plane model by default (without -s/-sf options)
    else {
      on_model[i] = i % 2 != 0;

      // Random x, y in [-1, 1)
      (*cloud)[i].x = 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;
      (*cloud)[i].y = 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;

      // Even points (50%): outliers with random z coordinate
      if (i % 2 == 0) {
        (*cloud)[i].z = 2.0 * rand() / (RAND_MAX + 1.0) - 1.0;
      }
      // Odd points (50%): inliers that satisfy plane equation z = -(x + y)
      else {
        (*cloud)[i].z = -1 * ((*cloud)[i].x + (*cloud)[i].y);
      }
    }
  }

  // Vector to store indices of inlier points (that fit the model)
  std::vector<int> inliers;
  // Plane: a, b, c, d of ax + by + cz + d = 0. Sphere: center and radius
  Eigen::VectorXf coefficients;

  // Create sample consensus models for RANSAC:
  // - model_s: sphere model (center and radius)
  // - model_p: plane model (ax + by + cz + d = 0)
  pcl::SampleConsensusModelSphere<pcl::PointXYZ>::Ptr model_s(
    new pcl::SampleConsensusModelSphere<pcl::PointXYZ>(cloud));
  pcl::SampleConsensusModelPlane<pcl::PointXYZ>::Ptr model_p(
    new pcl::SampleConsensusModelPlane<pcl::PointXYZ>(cloud));

  // Execute RANSAC to fit a plane (option -f) or a sphere (option -sf)
  const bool fit_plane = pcl::console::find_argument(argc, argv, "-f") >= 0;
  const bool fit_sphere = !fit_plane && pcl::console::find_argument(argc, argv, "-sf") >= 0;
  if (fit_plane || fit_sphere) {
    pcl::SampleConsensusModel<pcl::PointXYZ>::Ptr model = model_p;
    if (fit_sphere) {
      model = model_s;
    }
    pcl::RandomSampleConsensus<pcl::PointXYZ> ransac(model);

    // Set distance threshold: points within 0.01 units are considered inliers
    ransac.setDistanceThreshold(DISTANCE_THRESHOLD);

    // Compute the best model that fits the data
    if (!ransac.computeModel()) {
      std::cerr << "Error: RANSAC found no model" << std::endl;
      return EXIT_FAILURE;
    }

    // Get indices of points that fit the model (inliers), and the model itself
    ransac.getInliers(inliers);
    ransac.getModelCoefficients(coefficients);
  }

  // Report it next to the truth, which is known because the cloud is synthetic
  const int generated = static_cast<int>(std::count(on_model.begin(), on_model.end(), true));
  const std::string shape = sphere ? "sphere" : "plane";
  std::cout << "Generated " << cloud->size() << " points: " << generated << " on the " << shape
            << " and " << cloud->size() - generated << " outliers" << std::endl;
  if (fit_plane || fit_sphere) {
    printModel(coefficients, fit_sphere, sphere == fit_sphere);
    std::cout << "Points within " << DISTANCE_THRESHOLD << " of it: " << inliers.size();
    if (sphere == fit_sphere) {
      const auto recovered = std::count_if(inliers.begin(), inliers.end(),
          [&](int i) {return on_model[i];});
      std::cout << ", " << recovered << " of the " << generated << " of the " << shape
                << " and " << inliers.size() - recovered << " outliers";
    }
    std::cout << std::endl;
  } else {
    std::cout << "Nothing is fitted: use " << (sphere ? "-sf" : "-f") << " to fit the "
              << shape << " with RANSAC" << std::endl;
  }

  // Copy only inlier points (that fit the model) to final cloud
  // This extracts from original set only those points identified by RANSAC
  pcl::copyPointCloud(*cloud, inliers, *final);

  // Create visualizer and show appropriate points according to options:
  // - If -f or -sf was used: show only inliers (points that fit the model)
  // - Without options or only -s: show all points (inliers + outliers)
  pcl::visualization::PCLVisualizer::Ptr viewer;
  if (fit_plane || fit_sphere) {
    viewer = simpleVis(final);  // Show only points that fit the model
  } else {
    viewer = simpleVis(cloud);  // Show all generated points
  }

  // Main visualization loop
  // Updates window every 100ms until user closes it
  while (!viewer->wasStopped()) {
    viewer->spinOnce(100);                                   // Process interface events
    std::this_thread::sleep_for(std::chrono::milliseconds(100));  // Wait 100 milliseconds
  }

  return EXIT_SUCCESS;
}
