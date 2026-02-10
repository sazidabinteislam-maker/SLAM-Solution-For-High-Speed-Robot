#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from geometry_msgs.msg import PoseWithCovarianceStamped
import time

def main():
    rclpy.init()
    node = Node('set_initial_pose')
    publisher = node.create_publisher(PoseWithCovarianceStamped, '/initialpose', 10)
    
    # Wait a bit for subscribers
    time.sleep(1.0)
    
    msg = PoseWithCovarianceStamped()
    msg.header.stamp = node.get_clock().now().to_msg()
    msg.header.frame_id = 'map'
    
    # Set initial pose (0, 0, 0) - adjust these values if your robot spawns elsewhere
    msg.pose.pose.position.x = 0.0
    msg.pose.pose.position.y = 0.0
    msg.pose.pose.position.z = 0.0
    msg.pose.pose.orientation.x = 0.0
    msg.pose.pose.orientation.y = 0.0
    msg.pose.pose.orientation.z = 0.0
    msg.pose.pose.orientation.w = 1.0
    
    # Set covariance (uncertainty in initial pose)
    # Diagonal matrix: [x_var, xy_cov, xz_cov, xroll_cov, xpitch_cov, xyaw_cov,
    #                   yx_cov, y_var, yz_cov, yroll_cov, ypitch_cov, yyaw_cov,
    #                   ... (36 values total for 6x6 matrix)]
    covariance = [0.25, 0.0, 0.0, 0.0, 0.0, 0.0,
                  0.0, 0.25, 0.0, 0.0, 0.0, 0.0,
                  0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                  0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                  0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                  0.0, 0.0, 0.0, 0.0, 0.0, 0.06853891945200942]
    msg.pose.covariance = covariance
    
    node.get_logger().info('Publishing initial pose to /initialpose')
    publisher.publish(msg)
    
    # Give it a moment to publish
    time.sleep(0.5)
    
    node.get_logger().info('Initial pose published successfully')
    rclpy.shutdown()

if __name__ == '__main__':
    main()

