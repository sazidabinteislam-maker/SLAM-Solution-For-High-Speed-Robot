#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <nav_msgs/msg/odometry.hpp>

#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <deque>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

struct ImageTask {
  cv::Mat image;
  std_msgs::msg::Header header;
  double omega_z;
  double vx;
  double vy;
};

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

    // Parameters (can be tuned from command line)
    exposure_time_ = this->declare_parameter("exposure_time", 1.0 / 30.0); // seconds
    fx_            = this->declare_parameter("fx", 530.0);               // pixels
    max_kernel_    = this->declare_parameter("max_kernel", 31);
    blur_strength_ = this->declare_parameter("blur_strength", 2.5);     // multiplier for blur effect
    velocity_history_size_ = this->declare_parameter("velocity_history_size", 3); // frames to accumulate

    // Start worker thread for image processing
    worker_thread_ = std::thread(&MotionBlurNode::processingWorker, this);

    RCLCPP_INFO(this->get_logger(), "Adaptive motion blur node started (multithreaded)");
  }

  ~MotionBlurNode()
  {
    // Signal worker thread to stop
    {
      std::unique_lock<std::mutex> lock(queue_mutex_);
      shutdown_requested_ = true;
    }
    queue_cv_.notify_one();
    
    // Wait for worker thread to finish
    if (worker_thread_.joinable())
    {
      worker_thread_.join();
    }
  }

private:
  // Store velocity data with timestamps
  void odomCallback(const nav_msgs::msg::Odometry::SharedPtr msg)
  {
    omega_z_ = msg->twist.twist.angular.z;
    vx_ = msg->twist.twist.linear.x;
    vy_ = msg->twist.twist.linear.y;
    
    // Store velocity history for adaptive blur
    velocity_history_.push_back({omega_z_, vx_, vy_});
    if (velocity_history_.size() > static_cast<size_t>(velocity_history_size_))
    {
      velocity_history_.pop_front();
    }
  }

  // Generate directional motion blur kernel using OpenCV's getRotationMatrix2D
  cv::Mat createAdaptiveMotionKernel(int k, double angle)
  {
    cv::Mat kernel = cv::Mat::zeros(k, k, CV_32F);
    
    // Create line in center with given angle
    int center = k / 2;
    for (int i = 0; i < k; i++)
    {
      double x = (i - center) * std::cos(angle);
      double y = (i - center) * std::sin(angle);
      
      int px = center + static_cast<int>(std::round(x));
      int py = center + static_cast<int>(std::round(y));
      
      if (px >= 0 && px < k && py >= 0 && py < k)
      {
        kernel.at<float>(py, px) = 1.0f / k;
      }
    }
    return kernel;
  }

  // Non-blocking callback: just queue the image and velocity
  void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg)
  {
    cv::Mat img = cv_bridge::toCvCopy(msg, "rgb8")->image;

    // Calculate average velocity from history for adaptive blur
    double avg_omega_z = 0.0, avg_vx = 0.0, avg_vy = 0.0;
    for (const auto& vel : velocity_history_)
    {
      avg_omega_z += vel[0];
      avg_vx += vel[1];
      avg_vy += vel[2];
    }
    if (!velocity_history_.empty())
    {
      avg_omega_z /= velocity_history_.size();
      avg_vx /= velocity_history_.size();
      avg_vy /= velocity_history_.size();
    }

    // Queue the task (non-blocking)
    {
      std::unique_lock<std::mutex> lock(queue_mutex_);
      image_queue_.push({img, msg->header, avg_omega_z, avg_vx, avg_vy});
    }
    queue_cv_.notify_one();
  }

  // Worker thread function: processes images asynchronously
  void processingWorker()
  {
    while (true)
    {
      ImageTask task;
      
      {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        // Wait for task or shutdown signal
        queue_cv_.wait(lock, [this] { return !image_queue_.empty() || shutdown_requested_; });

        if (shutdown_requested_ && image_queue_.empty())
        {
          break;
        }

        if (image_queue_.empty())
        {
          continue;
        }

        task = image_queue_.front();
        image_queue_.pop();
      }

      // Process the image (outside the lock)
      cv::Mat img = task.image.clone();

      // Only blur for angular motion (rotation), ignore linear motion
      double rotation_blur = std::abs(task.omega_z) * exposure_time_ * fx_;
      
      // Combine with strength multiplier
      int k = static_cast<int>(rotation_blur * blur_strength_);

      // Clamp and enforce odd kernel size
      k = std::min(max_kernel_, std::max(3, k));
      if (k % 2 == 0) k++;

      if (k >= 3)
      {
        // Apply horizontal blur kernel (angular motion causes horizontal streaks)
        cv::Mat kernel = cv::Mat::zeros(k, k, CV_32F);
        kernel.row(k / 2).setTo(1.0f / k);
        cv::filter2D(img, img, -1, kernel);
      }

      // Publish the blurred image
      auto out_msg = cv_bridge::CvImage(task.header, "rgb8", img).toImageMsg();
      image_pub_->publish(*out_msg);
    }
  }

  // ROS interfaces
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
  rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;

  // State
  double omega_z_ = 0.0;
  double vx_ = 0.0;
  double vy_ = 0.0;
  std::deque<std::array<double, 3>> velocity_history_;  // [omega_z, vx, vy]

  // Threading
  std::thread worker_thread_;
  std::queue<ImageTask> image_queue_;
  std::mutex queue_mutex_;
  std::condition_variable queue_cv_;
  bool shutdown_requested_ = false;

  // Parameters
  double exposure_time_;
  double fx_;
  int max_kernel_;
  double blur_strength_;
  int velocity_history_size_;
};

int main(int argc, char **argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<MotionBlurNode>());
  rclcpp::shutdown();
  return 0;
}
