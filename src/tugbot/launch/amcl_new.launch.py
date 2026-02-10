from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import ExecuteProcess
import os
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    map_file = os.path.join(get_package_share_directory('tugbot'), 'map', 'warehouse_map.yaml')
    amcl_config_file = os.path.join(get_package_share_directory('tugbot'), 'config', 'amcl_new_config.yaml')


    map_node = Node(
        package = "nav2_map_server",
        executable="map_server",
        name="map_server",
        output="screen",
        parameters = [

            {"yaml_filename": map_file}
        ]
    )
    amcl_node = Node(
        package="nav2_amcl",
        executable="amcl",
        name="amcl",
        output="screen",
        parameters=[
            amcl_config_file
        ]
    )
    map_config_cmd = ExecuteProcess(cmd = ["bash", "-c", "sleep 2 && ros2 lifecycle set /map_server configure"], output='screen')
    map_activate_cmd = ExecuteProcess(cmd = ["bash", "-c", "sleep 4 && ros2 lifecycle set /map_server activate"], output='screen')
    amcl_config_cmd = ExecuteProcess(cmd = ["bash", "-c", "sleep 6 && ros2 lifecycle set /amcl configure"], output='screen')
    amcl_activate_cmd = ExecuteProcess(cmd = ["bash", "-c", "sleep 8 && ros2 lifecycle set /amcl activate"], output='screen')
    return LaunchDescription(
        [
            map_node,
            amcl_node,
            map_config_cmd,
            map_activate_cmd,
            amcl_config_cmd,
            amcl_activate_cmd

        ]
    )