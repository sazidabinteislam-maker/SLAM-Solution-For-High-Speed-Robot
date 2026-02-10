from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import ExecuteProcess, TimerAction
from ament_index_python.packages import get_package_share_directory
import os



def generate_launch_description():
    map_yaml_path = os.path.join(
        get_package_share_directory("tugbot"), "map", "warehouse_map.yaml"
    )

    amcl_config = os.path.join(
        get_package_share_directory("tugbot"), "config", "amcl_global.yaml"
    )
    
    # # Reset odom to base_link transform to 0 (only once at startup)
    # reset_transform = ExecuteProcess(
    #     cmd=["bash", "-c", "sleep 0.5 && ros2 service call /tf2_frames_publisher reset_frames std_srvs/srv/Empty 2>/dev/null || ros2 topic pub --once /reset_odom geometry_msgs/TransformStamped '{header: {stamp: {sec: 0, nsec: 0}, frame_id: odom}, child_frame_id: base_link, transform: {translation: {x: 0.0, y: 0.0, z: 0.0}, rotation: {x: 0.0, y: 0.0, z: 0.0, w: 1.0}}}'"],
    #     output="screen"
    # )

    # # Publish zero odometry to reset odometry
    # reset_odom = ExecuteProcess(
    #     cmd=["bash", "-c", "sleep 0.7 && ros2 topic pub --once /odom nav_msgs/Odometry '{header: {stamp: {sec: 0, nsec: 0}, frame_id: odom}, child_frame_id: base_link, pose: {pose: {position: {x: 0.0, y: 0.0, z: 0.0}, orientation: {x: 0.0, y: 0.0, z: 0.0, w: 1.0}}, covariance: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]}, twist: {twist: {linear: {x: 0.0, y: 0.0, z: 0.0}, angular: {x: 0.0, y: 0.0, z: 0.0}}, covariance: [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]}}'"],
    #     output="screen"
    # )
    
    map_server_node = Node(
        package="nav2_map_server",
        executable="map_server",
        name="map_server",
        output="screen",
        parameters=[{
            "yaml_filename": map_yaml_path,
            "use_sim_time": True
        }],
    )

    

    amcl_node = Node(
        package = "nav2_amcl",
        executable = "amcl",
        name = "amcl",
        output = "screen",
        parameters = [amcl_config]
    )
    # odom_to_baselink = Node(
    #     package='tf2_ros',
    #     executable='static_transform_publisher',
    #     name='odom_to_baselink',
    #     arguments=['0', '0', '0', '0', '0', '0', 'odom', 'base_link'],
    #     output='screen'
    # )

    # Lifecycle management for map_server
    map_server_configure = ExecuteProcess(
        cmd=["bash", "-c", "sleep 2 && ros2 lifecycle set /map_server configure"],
        output="screen"
    )

    map_server_activate = ExecuteProcess(
        cmd=["bash", "-c", "sleep 3 && ros2 lifecycle set /map_server activate"],
        output="screen"
    )

    # Lifecycle management for amcl
    amcl_configure = ExecuteProcess(
        cmd=["bash", "-c", "sleep 5 && ros2 lifecycle set /amcl configure"],
        output="screen"
    )

    amcl_activate = ExecuteProcess(
        cmd=["bash", "-c", "sleep 6 && ros2 lifecycle set /amcl activate"],
        output="screen"
    )
    
   
    return LaunchDescription([
        # reset_transform,
        # reset_odom,
        map_server_node, 
        amcl_node,
        # odom_to_baselink,
        map_server_configure,
        map_server_activate,
        amcl_configure,
        amcl_activate,
        
    ])    