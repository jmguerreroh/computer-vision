/**
 * @file main.cpp
 * @brief Entry point of the sensor_prep node
 * @author José Miguel Guerrero Hernández
 *
 * Republishes the wheels, the IMU and the camera of a StrataSLAM simulator
 * recording with the covariances a real driver would declare, and with an
 * optional camera blackout. Parameters and topics: sensor_prep.hpp.
 */

#include <memory>

#include <rclcpp/rclcpp.hpp>
#include "slam_demo/sensor_prep.hpp"

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<slam_demo::SensorPrep>());
  rclcpp::shutdown();
  return 0;
}
