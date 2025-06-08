from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='message',
            executable='message_node',
            name='message_node',
            namespace='trashbin/message',
            output='screen',
            parameters=['/home/shuo/Desktop/trashbin/trash_classification/ChenShuo/cpp_new/src/message/config/message_params.yaml']
        )
    ])