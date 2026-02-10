from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os   
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.actions import IncludeLaunchDescription


bridge_conf = os.path.join(get_package_share_directory('tugbot'), "config", "bridge_config.yaml")

def generate_launch_description():
    # Bridge node for Gazebo-ROS communication
    bridge_node = Node(
        package="ros_gz_bridge",
        executable="parameter_bridge",
        name="bridge_node",
        parameters=[
            {"config_file": bridge_conf},
            {"use_sim_time": True}
        ],
        output="screen"
    )
    
        # Omni lidar transform (static)
    omni_lidar_tf = Node(
        package="tf2_ros",
        executable="static_transform_publisher",
        name="static_tf_publisher_omni_lidar",
        arguments=[
            "--x", "-0.1855", 
            "--y", "0.0", 
            "--z", "0.5318",  # Corrected from 0.4 to 0.5318
            "--qx", "0.0", 
            "--qy", "0.0", 
            "--qz", "0.0", 
            "--qw", "1.0",
            "--frame-id", "base_link",
            "--child-frame-id", "tugbot/scan_omni/scan_omni"
        ]
    )

    # Front camera transform (static)
    front_camera_tf = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='front_camera_tf',
        arguments=[
            "--x", "0.0553",
            "--y", "0.0",
            "--z", "0.4323",
            "--qx", "0.0",
            "--qy", "0.0",
            "--qz", "0.0",
            "--qw", "1.0",
            "--frame-id", "base_link",
            "--child-frame-id", "tugbot/camera_front/camera_front"
        ]
    )

    # Back lidar transform (static, 180 degree rotation)
    back_lidar_tf = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='back_lidar_tf',
        arguments=[
            "--x", "-0.2075",
            "--y", "0.0",
            "--z", "0.205",
            "--qx", "0.0",
            "--qy", "0.0",
            "--qz", "1.0",
            "--qw", "0.0",
            "--frame-id", "base_link",
            "--child-frame-id", "tugbot/scan_back/scan_back"
        ]
    )

    # Front lidar transform (static)
    front_lidar_tf = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='front_lidar_tf',
        arguments=[
            "--x", "0.221",
            "--y", "0.0",
            "--z", "0.1404",
            "--qx", "0.0",
            "--qy", "0.0",
            "--qz", "0.0",
            "--qw", "1.0",
            "--frame-id", "base_link",
            "--child-frame-id", "tugbot/scan_front/scan_front"
        ]
    )

    # Front camera to color frame (with offset from SDF)
    front_camera_to_color_tf = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='front_camera_to_color_tf',
        arguments=[
            "--x", "0.0",
            "--y", "0.0325",  # Corrected from 0.0 to 0.0325
            "--z", "0.0125",  # Corrected from 0.0 to 0.0125
            "--qx", "0.0",
            "--qy", "0.0",
            "--qz", "0.0",
            "--qw", "1.0",
            "--frame-id", "tugbot/camera_front/camera_front",
            "--child-frame-id", "tugbot/camera_front/color"
        ]
    )

    # Front camera to depth frame (with offset from SDF)
    front_camera_to_depth_tf = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='front_camera_to_depth_tf',
        arguments=[
            "--x", "0.0",
            "--y", "0.0175",  # Corrected from 0.0 to 0.0175
            "--z", "0.0125",  # Corrected from 0.0 to 0.0125
            "--qx", "0.0",
            "--qy", "0.0",
            "--qz", "0.0",
            "--qw", "1.0",
            "--frame-id", "tugbot/camera_front/camera_front",
            "--child-frame-id", "tugbot/camera_front/depth"
        ]
    )
    tf_world_to_map = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='world_to_map_tf',
        arguments=[
            "--x", "0.0",
            "--y", "0.0",

            "--z", "0.0",
            "--qx", "0.0",
            "--qy", "0.0",
            "--qz", "0.0",
            "--qw", "1.0",
            "--frame-id", "world",
            "--child-frame-id", "map"
        ]
    )

    
    spawn_env = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(
                get_package_share_directory('ros_gz_sim'),
                'launch',
                'gz_sim.launch.py'
            )
        ),
        launch_arguments={
            'gz_args': os.path.join(
                get_package_share_directory('tugbot'),
                'world',
                'model1.sdf'
            )
        }.items()
    )
    motion_blur_node = Node(
        package='tugbot_orb3',
        executable='motion_blur',
        name='motion_blur_node',

        output='screen',
        respawn=False,
    )

    return LaunchDescription([
        bridge_node,
        omni_lidar_tf,
        front_camera_tf,
        back_lidar_tf,
        front_lidar_tf,
        front_camera_to_color_tf,
        front_camera_to_depth_tf,
        spawn_env,
        tf_world_to_map,
        motion_blur_node
        
    ])