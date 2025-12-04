import os
from launch import LaunchDescription
from launch.actions import ExecuteProcess, RegisterEventHandler, EmitEvent, OpaqueFunction
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch_ros.actions import Node

# --- Helper Function ---
# This runs immediately when called, blocking the launcher until pkill is done.
def kill_and_shutdown(context, *args, **kwargs):
    print("UI exited. Cleaning up other nodes...")
    
    # 1. Kill the Distance Node
    # '-f' matches the command line. We use 'distance_node' to catch 
    # both 'distance_node.py' and just 'distance_node'.
    os.system("pkill -f distance_node")
    
    # 2. Kill Turtlesim (just in case)
    os.system("pkill -f turtlesim_node")
    
    # 3. Trigger the Shutdown of the launcher itself
    return [EmitEvent(event=Shutdown())]

def generate_launch_description():
    
    # 1. UI Process (Terminal 3)
    ui_process = ExecuteProcess(
        cmd=[
            'gnome-terminal', '--wait', '--', 'ros2', 'run', 'assignment1_rt', 'ui_node'
        ],
        output='screen'
    )

    # 2. Distance Process (Terminal 2)
    # We use --wait so the launcher tracks it, but we will kill it manually via pkill.
    distance_process = ExecuteProcess(
        cmd=[
            'gnome-terminal', '--wait', '--', 'ros2', 'run', 'assignment1_rt', 'distance_node.py'
        ],
        output='screen'
    )

    # 3. Turtlesim Node
    turtlesim_node = Node(
        package='turtlesim',
        executable='turtlesim_node',
        name='turtlesim_node'
    )

    # 4. Spawner Node
    spawn_node = Node(
        package='assignment1_rt',
        executable='turtle_spawn.py',
        name='turtle_spawn'
    )

    # 5. Event Handler
    # When the UI Process (Terminal 3) finishes:
    # It calls our python function 'kill_and_shutdown' instead of just emitting an event.
    exit_event_handler = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=ui_process,
            on_exit=[
                OpaqueFunction(function=kill_and_shutdown)
            ]
        )
    )

    return LaunchDescription([
        turtlesim_node,
        distance_process,
        spawn_node,
        ui_process,
        exit_event_handler
    ])