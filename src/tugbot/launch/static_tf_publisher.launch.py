from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os



def generate_launch_description():
    omni_lidar_tf = Node(
        package="tf2_ros",
        executable="static_transform_publisher",
        name = "static_tf_publisher",
        arguments=["-0.1855","0.0","0.5318","0","0","0","1","base_link","tugbot/scan_omni/scan_omni"]
    )
    front_camera_tf =  Node(
            package='tf2_ros',
            executable='static_transform_publisher',
            name='front_camera_tf',
            arguments=['0.0553', '0.0', '0.4323', '0.0', '0.0', '0.0', 'base_link', 'tugbot/camera_front/camera_front']
        )
        
    # map_odom_tf - REMOVED: odometry should be dynamic, not static!
    # The odom->base_link transform must come from your wheel encoders/odometry
    # Let your robot's drive node publish this transform
    
    back_lidar_tf = Node(
            package='tf2_ros',
            executable='static_transform_publisher',
            name='back_lidar_tf',
            arguments=['-0.2075', '0.0', '0.205', '0.0', '0.0', '1.0', '0.0', 'base_link', 'tugbot/scan_back/scan_back']
        )
        # Static transform for front LIDAR
    front_lidar_tf = Node(
            package='tf2_ros',
            executable='static_transform_publisher',
            name='front_lidar_tf',
            arguments=['0.221', '0.0', '0.1404', '0.0', '0.0', '0.0', 'base_link', 'tugbot/scan_front/scan_front']
        )
    return LaunchDescription(
        [
            omni_lidar_tf,
            front_camera_tf,
            back_lidar_tf,
            front_lidar_tf
        ]
    )