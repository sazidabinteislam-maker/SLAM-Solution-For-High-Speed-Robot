#!/usr/bin/env python3
"""
Launch file for ORB-SLAM3 Monocular with TugBot
Remaps camera topics and sets up the monocular tracker
"""

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    # Get package directories
    orbslam3_package_dir = get_package_share_directory('orbslam3')
    tugbot_orb3_package_dir = get_package_share_directory('tugbot_orb3')
    
    # Define paths
    voc_file = '/home/xo/simulation_ws/src/orbslam3_ros2/vocabulary/ORBvoc.txt'
    config_file = os.path.join(tugbot_orb3_package_dir, 'config', 'gazebo_rgb_blurred.yaml')
    # config_file = '/home/peash/simulation_ws/src/orbslam3_ros2/config/monocular/TUM1.yaml'
    
    # Declare launch arguments
    use_sim_time_arg = DeclareLaunchArgument(
        'use_sim_time',
        default_value='true',
        description='Use simulation (Gazebo) clock if true'
    )
    
    # ORB-SLAM3 Monocular Node
    orbslam3_mono_node = Node(
        package='orbslam3',
        executable='mono',
        name='orbslam3_mono',
        arguments=[voc_file, config_file],
        remappings=[
            ('camera', '/camera_image_blurred'),
        ],
        output='screen',
        respawn=False,
    )
    
    # orbslam3_tf_publisher = Node(
    #     package='tf2_ros',
    #     executable='static_transform_publisher',
    #     name='orbslam3_tf_pub',
    #     arguments=[
    #         '--x', '0',
    #         '--y', '0', 
    #         '--z', '0',
    #         '--qx', '0',
    #         '--qy', '0',
    #         '--qz', '0',
    #         '--qw', '1.0',
    #         '--frame-id', 'map',
    #         '--child-frame-id', 'odom'
    #     ]
    # )
    
    
    return LaunchDescription([
        use_sim_time_arg,
        orbslam3_mono_node,
        # motion_blur_node,
        # orbslam3_tf_publisher
    ])
