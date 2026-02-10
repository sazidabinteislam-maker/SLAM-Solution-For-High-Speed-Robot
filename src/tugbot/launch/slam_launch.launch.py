from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os

config_file = os.path.join(get_package_share_directory("tugbot"), "config", "slam_toolbox.yaml")


def generate_launch_description():
    slam_node = Node(
        package="slam_toolbox",
        executable="asynchronous_slam_toolbox_node",
    )