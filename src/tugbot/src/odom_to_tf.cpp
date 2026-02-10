#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <tf2_ros/transform_broadcaster.h>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>

class OdomToTF : public rclcpp::Node
{
public:
    OdomToTF() : Node("odom_to_tf"), initial_pose_set_(false)
    {
        tf_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(this);
        
        subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/odom",
            10,
            std::bind(&OdomToTF::odom_callback, this, std::placeholders::_1));
        
        // Publisher for corrected odometry (optional, for other nodes that subscribe to /odom)
        odom_publisher_ = this->create_publisher<nav_msgs::msg::Odometry>(
            "/odom_corrected",
            10);
        
        RCLCPP_INFO(this->get_logger(), "odom_to_tf node started, listening to /odom");
        RCLCPP_INFO(this->get_logger(), "Will reset odometry to zero on first message");
    }

private:
    void odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
    {
        // Capture initial pose on first message
        if (!initial_pose_set_)
        {
            initial_pose_ = msg->pose.pose;
            
            // Convert initial orientation to quaternion for inverse calculation
            tf2::Quaternion q_init;
            tf2::fromMsg(initial_pose_.orientation, q_init);
            q_init_inverse_ = q_init.inverse();
            
            initial_pose_set_ = true;
            RCLCPP_INFO(this->get_logger(), 
                "Initial pose captured: x=%.3f, y=%.3f, z=%.3f", 
                initial_pose_.position.x, 
                initial_pose_.position.y, 
                initial_pose_.position.z);
        }
        
        // Calculate offset pose
        geometry_msgs::msg::Pose offset_pose;
        
        // Offset translation: subtract initial position
        offset_pose.position.x = msg->pose.pose.position.x - initial_pose_.position.x;
        offset_pose.position.y = msg->pose.pose.position.y - initial_pose_.position.y;
        offset_pose.position.z = msg->pose.pose.position.z - initial_pose_.position.z;
        
        // Offset orientation: multiply by inverse of initial orientation
        tf2::Quaternion q_current, q_offset;
        tf2::fromMsg(msg->pose.pose.orientation, q_current);
        q_offset = q_init_inverse_ * q_current;
        q_offset.normalize();
        offset_pose.orientation = tf2::toMsg(q_offset);
        
        // Publish transform with offset pose
        geometry_msgs::msg::TransformStamped t;
        t.header.stamp = msg->header.stamp;
        t.header.frame_id = msg->header.frame_id;
        t.child_frame_id = msg->child_frame_id;
        
        t.transform.translation.x = offset_pose.position.x;
        t.transform.translation.y = offset_pose.position.y;
        t.transform.translation.z = offset_pose.position.z;
        t.transform.rotation = offset_pose.orientation;
        
        tf_broadcaster_->sendTransform(t);
        
        // Optionally publish corrected odometry for other nodes
        nav_msgs::msg::Odometry corrected_odom = *msg;
        corrected_odom.pose.pose = offset_pose;
        odom_publisher_->publish(corrected_odom);
    }
    
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr subscription_;
    rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odom_publisher_;
    std::shared_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
    bool initial_pose_set_;
    geometry_msgs::msg::Pose initial_pose_;
    tf2::Quaternion q_init_inverse_;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<OdomToTF>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}