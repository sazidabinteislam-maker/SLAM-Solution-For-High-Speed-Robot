// #include "rclcpp/rclcpp.hpp"
// #include "sensor_msgs/msg/image.hpp"
// #include "sensor_msgs/msg/camera_info.hpp"
// #include "cv_bridge/cv_bridge.h"
// #include "message_filters/subscriber.h"
// #include "message_filters/sync_policies/approximate_time.h"
// #include "message_filters/synchronizer.h"

// class RGBDSyncNode : public rclcpp::Node
// {
// public:
//     RGBDSyncNode() : Node("rgbd_sync_custom"), msg_count_(0)
//     {
//         // Declare parameters
//         this->declare_parameter("slop", 1.0);
//         this->declare_parameter("queue_size", 100);

//         double slop = this->get_parameter("slop").as_double();
//         int queue_size = this->get_parameter("queue_size").as_int();

//         RCLCPP_INFO(this->get_logger(), "RGBD Sync Node started with slop=%.2f, queue=%d", slop, queue_size);

//         // Subscribers using message_filters
//         rgb_sub_.subscribe(this, "/camera_front_image");
//         depth_sub_.subscribe(this, "/camera_front_depth_image");
//         info_sub_.subscribe(this, "/camera_front_info");

//         // ApproximateTimeSynchronizer
//         sync_ = std::make_shared<message_filters::Synchronizer<ApproxSyncPolicy>>(ApproxSyncPolicy(queue_size), rgb_sub_, depth_sub_, info_sub_);
//         sync_->registerCallback(std::bind(&RGBDSyncNode::syncCallback, this,
//                                          std::placeholders::_1,
//                                          std::placeholders::_2,
//                                          std::placeholders::_3));

//         // Publishers
//         rgb_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/synced/rgb/image", 30);
//         depth_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/synced/depth/image", 30);
//         info_pub_ = this->create_publisher<sensor_msgs::msg::CameraInfo>("/synced/camera_info", 30);
//     }

// private:
//     void syncCallback(const sensor_msgs::msg::Image::ConstSharedPtr rgb_msg,
//                       const sensor_msgs::msg::Image::ConstSharedPtr depth_msg,
//                       const sensor_msgs::msg::CameraInfo::ConstSharedPtr info_msg)
//     {
//         msg_count_++;

//         // Republish synchronized messages
//         rgb_pub_->publish(*rgb_msg);
//         depth_pub_->publish(*depth_msg);
//         info_pub_->publish(*info_msg);

//         if (msg_count_ % 10 == 0)
//         {
//             RCLCPP_INFO(this->get_logger(), "Synced %d message sets", msg_count_);
//         }
//     }

//     // Message filters
//     message_filters::Subscriber<sensor_msgs::msg::Image> rgb_sub_;
//     message_filters::Subscriber<sensor_msgs::msg::Image> depth_sub_;
//     message_filters::Subscriber<sensor_msgs::msg::CameraInfo> info_sub_;

//     typedef message_filters::sync_policies::ApproximateTime<sensor_msgs::msg::Image,
//                                                             sensor_msgs::msg::Image,
//                                                             sensor_msgs::msg::CameraInfo> ApproxSyncPolicy;

//     std::shared_ptr<message_filters::Synchronizer<ApproxSyncPolicy>> sync_;

//     // Publishers
//     rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr rgb_pub_;
//     rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr depth_pub_;
//     rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr info_pub_;

//     int msg_count_;
// };

// int main(int argc, char **argv)
// {
//     rclcpp::init(argc, argv);
//     auto node = std::make_shared<RGBDSyncNode>();
//     rclcpp::spin(node);
//     rclcpp::shutdown();
//     return 0;
// }
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "sensor_msgs/msg/camera_info.hpp"
#include "message_filters/subscriber.h"
#include "message_filters/sync_policies/approximate_time.h"
#include "message_filters/synchronizer.h"
#include <chrono>

class RGBDSyncNode : public rclcpp::Node
{
public:
    RGBDSyncNode() : Node("rgbd_sync_custom"), 
                     msg_count_(0),
                     rgb_count_(0),
                     depth_count_(0),
                     info_count_(0),
                     last_rgb_time_(0.0),
                     last_depth_time_(0.0),
                     last_info_time_(0.0)
    {
        // Declare parameters with descriptions
        this->declare_parameter("slop", 0.5);
        this->declare_parameter("queue_size", 50);
        this->declare_parameter("rgb_topic", "/camera_front_image");
        this->declare_parameter("depth_topic", "/camera_front_depth_image");
        this->declare_parameter("info_topic", "/camera_front_info");

        double slop = this->get_parameter("slop").as_double();
        int queue_size = this->get_parameter("queue_size").as_int();
        std::string rgb_topic = this->get_parameter("rgb_topic").as_string();
        std::string depth_topic = this->get_parameter("depth_topic").as_string();
        std::string info_topic = this->get_parameter("info_topic").as_string();

        RCLCPP_INFO(this->get_logger(), "========================================");
        RCLCPP_INFO(this->get_logger(), "RGBD Sync Node Configuration:");
        RCLCPP_INFO(this->get_logger(), "  Slop: %.3f seconds", slop);
        RCLCPP_INFO(this->get_logger(), "  Queue Size: %d", queue_size);
        RCLCPP_INFO(this->get_logger(), "  RGB Topic: %s", rgb_topic.c_str());
        RCLCPP_INFO(this->get_logger(), "  Depth Topic: %s", depth_topic.c_str());
        RCLCPP_INFO(this->get_logger(), "  Info Topic: %s", info_topic.c_str());
        RCLCPP_INFO(this->get_logger(), "========================================");

        // Create message_filters subscribers
        rgb_sub_.subscribe(this, rgb_topic);
        depth_sub_.subscribe(this, depth_topic);
        info_sub_.subscribe(this, info_topic);

        // Register individual callbacks for diagnostics
        rgb_sub_.registerCallback(std::bind(&RGBDSyncNode::rgbCallback, this, std::placeholders::_1));
        depth_sub_.registerCallback(std::bind(&RGBDSyncNode::depthCallback, this, std::placeholders::_1));
        info_sub_.registerCallback(std::bind(&RGBDSyncNode::infoCallback, this, std::placeholders::_1));

        // Create synchronizer with approximate time policy
        sync_ = std::make_shared<message_filters::Synchronizer<ApproxSyncPolicy>>(
            ApproxSyncPolicy(queue_size), rgb_sub_, depth_sub_, info_sub_);
        
        sync_->setMaxIntervalDuration(rclcpp::Duration::from_seconds(slop));
        sync_->registerCallback(std::bind(&RGBDSyncNode::syncCallback, this,
                                         std::placeholders::_1,
                                         std::placeholders::_2,
                                         std::placeholders::_3));

        // Create publishers
        rgb_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/synced/rgb/image", 10);
        depth_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/synced/depth/image", 10);
        info_pub_ = this->create_publisher<sensor_msgs::msg::CameraInfo>("/synced/camera_info", 10);

        // Create diagnostic timer (report every 5 seconds)
        diagnostic_timer_ = this->create_wall_timer(
            std::chrono::seconds(5),
            std::bind(&RGBDSyncNode::publishDiagnostics, this));

        RCLCPP_INFO(this->get_logger(), "Node initialized. Waiting for synchronized messages...");
    }

private:
    // Typedef MUST be in one line or use using statement
    typedef message_filters::sync_policies::ApproximateTime<sensor_msgs::msg::Image, sensor_msgs::msg::Image, sensor_msgs::msg::CameraInfo> ApproxSyncPolicy;

    // Individual topic callbacks for diagnostics
    void rgbCallback(const sensor_msgs::msg::Image::ConstSharedPtr msg)
    {
        rgb_count_++;
        last_rgb_time_ = msg->header.stamp.sec + msg->header.stamp.nanosec * 1e-9;
    }

    void depthCallback(const sensor_msgs::msg::Image::ConstSharedPtr msg)
    {
        depth_count_++;
        last_depth_time_ = msg->header.stamp.sec + msg->header.stamp.nanosec * 1e-9;
    }

    void infoCallback(const sensor_msgs::msg::CameraInfo::ConstSharedPtr msg)
    {
        info_count_++;
        last_info_time_ = msg->header.stamp.sec + msg->header.stamp.nanosec * 1e-9;
    }

    // Main synchronization callback
    void syncCallback(const sensor_msgs::msg::Image::ConstSharedPtr rgb_msg,
                      const sensor_msgs::msg::Image::ConstSharedPtr depth_msg,
                      const sensor_msgs::msg::CameraInfo::ConstSharedPtr info_msg)
    {
        msg_count_++;

        // Calculate timestamp differences for logging
        double rgb_time = rgb_msg->header.stamp.sec + rgb_msg->header.stamp.nanosec * 1e-9;
        double depth_time = depth_msg->header.stamp.sec + depth_msg->header.stamp.nanosec * 1e-9;
        double info_time = info_msg->header.stamp.sec + info_msg->header.stamp.nanosec * 1e-9;

        double rgb_depth_diff = std::abs(rgb_time - depth_time);
        double rgb_info_diff = std::abs(rgb_time - info_time);
        double depth_info_diff = std::abs(depth_time - info_time);

        // Republish synchronized messages
        rgb_pub_->publish(*rgb_msg);
        depth_pub_->publish(*depth_msg);
        info_pub_->publish(*info_msg);

        // Log every 10 successful syncs
        if (msg_count_ % 10 == 0)
        {
            RCLCPP_INFO(this->get_logger(), 
                "Synced %d sets | Time diffs: RGB-Depth=%.3fs, RGB-Info=%.3fs, Depth-Info=%.3fs",
                msg_count_, rgb_depth_diff, rgb_info_diff, depth_info_diff);
        }
    }

    // Periodic diagnostics
    void publishDiagnostics()
    {
        // Calculate sync success rate
        int total_received = std::min({rgb_count_, depth_count_, info_count_});
        double sync_rate = (total_received > 0) ? (100.0 * msg_count_ / total_received) : 0.0;

        RCLCPP_INFO(this->get_logger(), "========== Sync Diagnostics ==========");
        RCLCPP_INFO(this->get_logger(), "Messages Received:");
        RCLCPP_INFO(this->get_logger(), "  RGB:   %d (last stamp: %.3f)", rgb_count_, last_rgb_time_);
        RCLCPP_INFO(this->get_logger(), "  Depth: %d (last stamp: %.3f)", depth_count_, last_depth_time_);
        RCLCPP_INFO(this->get_logger(), "  Info:  %d (last stamp: %.3f)", info_count_, last_info_time_);
        RCLCPP_INFO(this->get_logger(), "Synced Sets: %d (%.1f%% success rate)", msg_count_, sync_rate);

        // Calculate current time differences
        if (rgb_count_ > 0 && depth_count_ > 0 && info_count_ > 0)
        {
            double rgb_depth_diff = std::abs(last_rgb_time_ - last_depth_time_);
            double rgb_info_diff = std::abs(last_rgb_time_ - last_info_time_);
            
            RCLCPP_INFO(this->get_logger(), "Current Time Diffs:");
            RCLCPP_INFO(this->get_logger(), "  RGB-Depth: %.3fs", rgb_depth_diff);
            RCLCPP_INFO(this->get_logger(), "  RGB-Info:  %.3fs", rgb_info_diff);
        }

        // Warnings
        if (rgb_count_ == 0)
        {
            RCLCPP_WARN(this->get_logger(), "WARNING: No RGB messages received!");
        }
        if (depth_count_ == 0)
        {
            RCLCPP_WARN(this->get_logger(), "WARNING: No Depth messages received!");
        }
        if (info_count_ == 0)
        {
            RCLCPP_WARN(this->get_logger(), "WARNING: No CameraInfo messages received!");
        }
        if (msg_count_ == 0 && total_received > 10)
        {
            RCLCPP_WARN(this->get_logger(), 
                "WARNING: Received messages but no successful sync! Check timestamp alignment or increase slop parameter.");
        }
        
        RCLCPP_INFO(this->get_logger(), "======================================");
    }

    // Message filter subscribers
    message_filters::Subscriber<sensor_msgs::msg::Image> rgb_sub_;
    message_filters::Subscriber<sensor_msgs::msg::Image> depth_sub_;
    message_filters::Subscriber<sensor_msgs::msg::CameraInfo> info_sub_;

    // Synchronizer
    std::shared_ptr<message_filters::Synchronizer<ApproxSyncPolicy>> sync_;

    // Publishers
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr rgb_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr depth_pub_;
    rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr info_pub_;

    // Diagnostic timer
    rclcpp::TimerBase::SharedPtr diagnostic_timer_;

    // Counters for diagnostics
    int msg_count_;
    int rgb_count_;
    int depth_count_;
    int info_count_;
    double last_rgb_time_;
    double last_depth_time_;
    double last_info_time_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    
    try
    {
        auto node = std::make_shared<RGBDSyncNode>();
        rclcpp::spin(node);
    }
    catch (const std::exception& e)
    {
        RCLCPP_ERROR(rclcpp::get_logger("rgbd_sync"), "Exception: %s", e.what());
        return 1;
    }
    
    rclcpp::shutdown();
    return 0;
}