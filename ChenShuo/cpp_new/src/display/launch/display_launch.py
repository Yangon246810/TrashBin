from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription(
        [
            Node(
                package="display",
                executable="display_node",
                name="display_node",
                namespace="trashbin/display",
                output="screen",
                parameters=["/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/cpp_new/src/display/config/display_params.yaml"],
            )
        ]
    )
