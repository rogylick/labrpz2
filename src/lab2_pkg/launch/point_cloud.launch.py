from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import ComposableNodeContainer
from launch_ros.descriptions import ComposableNode


def generate_launch_description():
    intra_arg = DeclareLaunchArgument('intra_process', default_value='true')
    intra = LaunchConfiguration('intra_process')

    container = ComposableNodeContainer(
        name='cloud_container',
        namespace='',
        package='rclcpp_components',
        executable='component_container',
        composable_node_descriptions=[
            ComposableNode(
                package='lab2_pkg',
                plugin='lab2_namespace::CloudPublisher',
                name='cloud_publisher',
                extra_arguments=[{'use_intra_process_comms': intra}],
            ),
            ComposableNode(
                package='lab2_pkg',
                plugin='lab2_namespace::CloudSubscriber',
                name='cloud_subscriber',
                extra_arguments=[{'use_intra_process_comms': intra}],
            ),
        ],
        output='screen',
    )

    return LaunchDescription([intra_arg, container])
