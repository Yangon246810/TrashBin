from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='classify',
            executable='classify_node',
            name='classify_node',
            output='screen',
            parameters=['config/classify_params.yaml']  # 路径根据实际情况调整
        )
    ])