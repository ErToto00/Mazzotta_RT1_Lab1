# Research Track 1 - Assignment 1 (ROS 2)

## Project Overview
This project implements a control system for a dual-turtle simulation using ROS 2. It includes a custom UI for user control, automatic collision avoidance (screen boundaries and the other turtle), and a distance monitoring system.

## Nodes Description

### 1. `ui_node` (C++)
- **Description**: A command-line interface for controlling the turtles.
- **Functionality**:
    - Allows the user to select which turtle to control (Turtle 1 or 2) or the shutdown of the program via the 'q' key.
    - Accepts Linear and Angular velocities inputs. A positive linear velocity corresponds to a forward motion and a positive angular velocity corresponds to a counter-clockwise rotation.
    - Publishes velocity commands to `/turtleX/cmd_vel`.
    - Commands last for 1 second before stopping the turtle. After that time window, a new selection is permitted

### 2. `distance_node.py` (Python)
- **Description**: A monitor node that handles collision avoidance and distance tracking.
- **Functionality**:
    - **Distance Monitoring**: Computes and publishes the Euclidean distance between Turtle 1 and Turtle 2 to the `/turtle_distance` topic.
    - **Wall Collision Avoidance**: Detects if a turtle is approaching the boundaries. If detected, it stops the turtle and moves it backward.
    - **Turtle Collision Avoidance**: Detects if the two turtles are too close (< 1.5 units). If detected, it overrides user control to stop and moves the selected turtle backward.
    - **State Machine**: Uses a state machine (IDLE, STOPPING, TURNING, MOVING) to manage avoidance maneuvers.

### 3. `turtle_spawn.py` (Python)
- **Description**: A service client node.
- **Functionality**:
    - Waits for the `/spawn` service.
    - Spawns a second turtle named `turtle2` at coordinates (7.0, 7.0).

### 4. `launcher.py` (Launch File)
- **Description**: Orchestrates the startup of the entire system.
- **Functionality**:
    - Launches `turtlesim_node`.
    - Runs `turtle_spawn.py` to add the second turtle.
    - Opens `distance_node.py` in a separate terminal.
    - Opens `ui_node` in a separate terminal for user input.
    - Handles command-line shutdown: Closing the UI terminal automatically kills the other nodes.

## Installation and Running

### Prerequisites
- ROS 2 Jazzy
- `turtlesim` package
- `colcon` package
- `turtle_spawn.py` script

### Build
Navigate to your workspace root and build the package:
```bash
colcon build --packages-select assignment1_rt
source install/setup.bash
```

### Run
Launch the entire system with a single command:
```bash
ros2 launch assignment1_rt launcher.py
```

## System Architecture
```mermaid
graph TD
    UI[UI Node] -->|/turtleX/cmd_vel| Sim[Turtlesim]
    Sim -->|/turtleX/pose| Dist[Distance Node]
    Dist -->|/turtle_distance| DistTopic((/turtle_distance))
    Dist -->|Override /turtleX/cmd_vel| Sim
    Spawn[Spawner Node] -->|/spawn| Sim
```

## Exam changes

### ui_node.cpp
The while loop inside the `main` function has two new selections from the menu:
* **2: Spawn a new turtle** Takes as input the coordinates `x,y` and orientation `theta` of the new turtle and its name. Spawns the new turtle in the desired position and orientation.
* **3: Teleport a turtle** Takes as input the name of the turtle to teleport and the new coordinates `x,y` and orientation `theta`. Kills the turtle in the old position and spawns it in the new one.
