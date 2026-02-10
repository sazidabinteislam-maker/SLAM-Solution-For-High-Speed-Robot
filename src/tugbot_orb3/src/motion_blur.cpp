#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>

class MotionBlurNode : public rclcpp::Node
{
public:
  MotionBlurNode() : Node("motion_blur_node")
  {
    image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
      "/camera_image", 10,
      std::bind(&MotionBlurNode::imageCallback, this, std::placeholders::_1));

    odom_sub_ = this->create_subscription<nav_msgs::msg::Odometry>(
      "/odom_gz", 10,
      std::bind(&MotionBlurNode::odomCallback, this, std::placeholders::_1));

    image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
      "/camera_image_blurred", 10);

    scale_ = this->declare_parameter("blur_scale", 8.0);

    RCLCPP_INFO(this->get_logger(), "Motion blur node started");
  }

private:
  void odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg)
  {
    omega_z_ = msg->twist.twist.angular.z;
  }

  void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
  {
    cv::Mat img = cv_bridge::toCvCopy(msg, "rgb8")->image;

    int k = std::min(31, int(std::abs(omega_z_) * scale_));
    if (k % 2 == 0) k++;

    if (k >= 3)
      cv::GaussianBlur(img, img, cv::Size(k, k), 0);

    auto out_msg =
      cv_bridge::CvImage(msg->header, "rgb8", img).toImageMsg();

    image_pub_->publish(*out_msg);
  }

  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
  rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;

  double omega_z_ = 0.0;
  double scale_;
};

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MotionBlurNode>());
  rclcpp::shutdown();
  return 0;
}
