/**
 * @file sensor_prep.hpp
 * @brief Declaration of SensorPrep
 * @author José Miguel Guerrero Hernández
 *
 * Sits between a recording of the StrataSLAM simulator and the nodes that use
 * it, and does to the simulated sensors what a real driver, or a real
 * corridor, would do:
 *
 *  - Wheels (/raw/wheel/odometry -> /wheel/odometry). The simulator gives
 *    only the pose; a real base driver also gives the velocity, which is what
 *    robot_localization fuses. The node differentiates the pose and fills the
 *    covariance of the velocity from wheel_sigma_v and wheel_sigma_w.
 *  - IMU (/raw/imu -> /imu/data). Fills the covariance of the angular
 *    velocity and the acceleration from gyro_sigma and accel_sigma, and marks
 *    the orientation as not measured (REP 145).
 *  - Camera (the topics in camera_topics, prefixed with /raw). Passes them on
 *    untouched, except during blackout_duration seconds from blackout_start
 *    (counted from the first image), when it drops them all.
 *
 * The simulator publishes the wheel pose with a zero covariance, which a filter
 * reads as "this sensor never makes a mistake", and the gyroscope with the
 * covariance of its noise only, not of its bias. The covariance is the R of the
 * Kalman filter, so here it is a parameter: setting it wrong on purpose is one
 * of the exercises.
 */

#ifndef SLAM_DEMO__SENSOR_PREP_HPP_
#define SLAM_DEMO__SENSOR_PREP_HPP_

#include <memory>
#include <string>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <sensor_msgs/msg/imu.hpp>

namespace slam_demo
{

class SensorPrep : public rclcpp::Node
{
public:
  SensorPrep();

private:
  void wheel_callback(const nav_msgs::msg::Odometry::SharedPtr msg);
  void imu_callback(const sensor_msgs::msg::Imu::SharedPtr msg);
  void camera_callback(size_t index, std::shared_ptr<const rclcpp::SerializedMessage> msg);

  // Wheels
  rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr wheel_sub_;
  rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr wheel_pub_;
  nav_msgs::msg::Odometry::SharedPtr last_wheel_;
  double wheel_sigma_v_, wheel_sigma_w_;

  // IMU
  rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr imu_sub_;
  rclcpp::Publisher<sensor_msgs::msg::Imu>::SharedPtr imu_pub_;
  double gyro_sigma_, accel_sigma_;

  // Camera: relayed without deserializing, whatever the message type
  std::vector<rclcpp::GenericSubscription::SharedPtr> camera_subs_;
  std::vector<rclcpp::GenericPublisher::SharedPtr> camera_pubs_;
  double blackout_start_, blackout_duration_;
  rclcpp::Time first_image_;
  bool started_ = false, in_blackout_ = false;
  size_t dropped_ = 0;
};

}  // namespace slam_demo

#endif  // SLAM_DEMO__SENSOR_PREP_HPP_
