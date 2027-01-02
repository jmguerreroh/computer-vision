/**
 * @file sensor_prep.cpp
 * @brief Covariances for the simulated wheels and IMU, and a camera blackout
 * @author José Miguel Guerrero Hernández
 *
 * Sits between a recording of the StrataSLAM simulator and the nodes that use
 * it, and does to the simulated sensors what a real driver, or a real
 * corridor, would do. The wheels get a velocity (differentiated from the pose)
 * and its covariance, the IMU gets its covariances, both from parameters, and
 * the camera topics are dropped for a while.
 *
 * The covariance of a message is the R of the Kalman filter that reads it, so
 * the four sigmas are parameters: a value smaller than the real error makes
 * robot_localization trust that sensor more than it deserves.
 */

#include "slam_demo/sensor_prep.hpp"

#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace slam_demo
{

namespace
{

double yaw_of(const geometry_msgs::msg::Quaternion & q)
{
  return std::atan2(2.0 * (q.w * q.z + q.x * q.y), 1.0 - 2.0 * (q.y * q.y + q.z * q.z));
}

// A 6x6 covariance (row-major, as in ROS messages) with a on the first three
// diagonal entries and b on the last three.
void set_diagonal(std::array<double, 36> & cov, double a, double b)
{
  cov.fill(0.0);
  for (int i = 0; i < 3; ++i) {
    cov[i * 7] = a;
    cov[(i + 3) * 7] = b;
  }
}

void set_diagonal(std::array<double, 9> & cov, double a)
{
  cov.fill(0.0);
  for (int i = 0; i < 3; ++i) {
    cov[i * 4] = a;
  }
}

}  // namespace

SensorPrep::SensorPrep()
: Node("sensor_prep")
{
  // Defaults: somewhat above the noise the simulator puts on each reading, to
  // leave room for what the filter does not model. The simulated wheels scale
  // each 50 ms step by a random factor (1 % sigma, so it averages out over a
  // run) and turn it by a random 0.0005 rad (0.01 rad/s of noise on the turn
  // rate); the gyroscope has 0.0024 rad/s of noise and a constant bias drawn
  // with a 0.002 rad/s sigma (-0.0005 rad/s about z in the S14 recording that
  // get_strataslam.sh exports), which the filter does not model.
  wheel_sigma_v_ = declare_parameter("wheel_sigma_v", 0.02);   // m/s
  wheel_sigma_w_ = declare_parameter("wheel_sigma_w", 0.02);   // rad/s
  gyro_sigma_ = declare_parameter("gyro_sigma", 0.005);        // rad/s
  accel_sigma_ = declare_parameter("accel_sigma", 0.05);       // m/s^2
  blackout_start_ = declare_parameter("blackout_start", 30.0);    // s from the first image
  blackout_duration_ = declare_parameter("blackout_duration", 0.0);  // s; 0: no blackout

  const auto topics = declare_parameter<std::vector<std::string>>("camera_topics", {
      "/camera/color/image_raw", "/camera/aligned_depth_to_color/image_raw",
      "/camera/color/camera_info", "/strataslam/features"});
  const auto types = declare_parameter<std::vector<std::string>>("camera_types", {
      "sensor_msgs/msg/Image", "sensor_msgs/msg/Image",
      "sensor_msgs/msg/CameraInfo", "strataslam_msgs/msg/FeatureFrame"});
  if (topics.size() != types.size()) {
    throw std::invalid_argument("camera_topics and camera_types must have the same length");
  }

  const rclcpp::QoS qos(10);
  wheel_pub_ = create_publisher<nav_msgs::msg::Odometry>("/wheel/odometry", qos);
  wheel_sub_ = create_subscription<nav_msgs::msg::Odometry>("/raw/wheel/odometry", qos,
      std::bind(&SensorPrep::wheel_callback, this, std::placeholders::_1));
  imu_pub_ = create_publisher<sensor_msgs::msg::Imu>("/imu/data", qos);
  imu_sub_ = create_subscription<sensor_msgs::msg::Imu>("/raw/imu", qos,
      std::bind(&SensorPrep::imu_callback, this, std::placeholders::_1));

  // Generic publishers and subscriptions move the serialized bytes: the node
  // needs no headers of the camera messages, not even StrataSLAM's own.
  for (size_t i = 0; i < topics.size(); ++i) {
    camera_pubs_.push_back(create_generic_publisher(topics[i], types[i], qos));
    camera_subs_.push_back(create_generic_subscription("/raw" + topics[i], types[i], qos,
      [this, i](std::shared_ptr<const rclcpp::SerializedMessage> msg) {
        camera_callback(i, msg);
        }));
  }

  RCLCPP_INFO(get_logger(), "wheels: sigma_v %.3f m/s, sigma_w %.3f rad/s; gyro %.4f rad/s",
      wheel_sigma_v_, wheel_sigma_w_, gyro_sigma_);
  if (blackout_duration_ > 0.0) {
    RCLCPP_INFO(get_logger(), "camera blackout from %.1f s to %.1f s",
        blackout_start_, blackout_start_ + blackout_duration_);
  }
}

void SensorPrep::wheel_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
{
  nav_msgs::msg::Odometry out = *msg;
  if (last_wheel_) {
    const double dt = (rclcpp::Time(msg->header.stamp) -
      rclcpp::Time(last_wheel_->header.stamp)).seconds();
    if (dt > 0.0) {
      // Displacement since the previous pose, in the frame of the robot at
      // that pose: forward (x) and to the left (y)
      const auto & p0 = last_wheel_->pose.pose;
      const auto & p1 = msg->pose.pose;
      const double yaw0 = yaw_of(p0.orientation);
      const double dx = p1.position.x - p0.position.x;
      const double dy = p1.position.y - p0.position.y;
      out.twist.twist.linear.x = (std::cos(yaw0) * dx + std::sin(yaw0) * dy) / dt;
      out.twist.twist.linear.y = (-std::sin(yaw0) * dx + std::cos(yaw0) * dy) / dt;
      out.twist.twist.angular.z =
        std::remainder(yaw_of(p1.orientation) - yaw0, 2.0 * M_PI) / dt;
    }
  }
  set_diagonal(out.twist.covariance, wheel_sigma_v_ * wheel_sigma_v_,
    wheel_sigma_w_ * wheel_sigma_w_);
  last_wheel_ = msg;
  wheel_pub_->publish(out);
}

void SensorPrep::imu_callback(const sensor_msgs::msg::Imu::SharedPtr msg)
{
  sensor_msgs::msg::Imu out = *msg;
  set_diagonal(out.angular_velocity_covariance, gyro_sigma_ * gyro_sigma_);
  set_diagonal(out.linear_acceleration_covariance, accel_sigma_ * accel_sigma_);
  out.orientation_covariance.fill(0.0);
  out.orientation_covariance[0] = -1.0;   // REP 145: no orientation in this message
  imu_pub_->publish(out);
}

void SensorPrep::camera_callback(
  size_t index, std::shared_ptr<const rclcpp::SerializedMessage> msg)
{
  const rclcpp::Time now = this->now();
  if (now.nanoseconds() == 0) {
    // No /clock from the recording yet (use_sim_time): the time is unknown
    camera_pubs_[index]->publish(*msg);
    return;
  }
  if (!started_) {
    first_image_ = now;
    started_ = true;
  }
  const double t = (now - first_image_).seconds();
  const bool blind = blackout_duration_ > 0.0 && t >= blackout_start_ &&
    t < blackout_start_ + blackout_duration_;
  if (blind != in_blackout_) {
    in_blackout_ = blind;
    if (blind) {
      RCLCPP_WARN(get_logger(), "camera blackout starts (t = %.1f s)", t);
    } else {
      RCLCPP_WARN(get_logger(), "camera back (t = %.1f s, %zu messages dropped)", t, dropped_);
    }
  }
  if (blind) {
    ++dropped_;
    return;
  }
  camera_pubs_[index]->publish(*msg);
}

}  // namespace slam_demo
