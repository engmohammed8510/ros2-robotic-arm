# ROS 2 Robotic Arm: URDF, Gazebo Simulation & Hardware Control
Team Members

[Mohamed Al-Shafie Siddig] - ID: [ا8510]

[Yehia mohamed ansary] - ID: [10477]

[Abdelrahman Mahmoud samy] - ID: [10460]

Complete ROS 2 workspace for a 4-DOF robotic arm featuring URDF modelling, synchronized Gazebo (gz sim / Ignition Gazebo 6) and RViz2 simulation, a Python trajectory publisher, a Tkinter GUI slider controller, and a USB Serial hardware bridge driving real servo motors via Arduino Uno.

## 1. Repository Structure

~~~text
arm_ws/
├── src/
│   ├── arm_description/       # URDF model, RViz2 config, and display launch file
│   ├── arm_gazebo/            # World SDF, ros_gz_bridge config, and simulation launch file
│   ├── arm_controller/        # Trajectory-to-Gazebo controller, Python publisher, and GUI sliders
│   └── arm_hardware_bridge/   # ROS 2 USB Serial bridge node for Arduino
└── firmware/
    └── arm_servo_controller/
        └── arm_servo_controller.ino  # Arduino Uno PWM servo firmware
~~~

## 2. Arm Kinematic Chain & Dimensions

Kinematic chain: `world -> base_link -> joint1 -> L1 -> joint2 -> L2 -> joint3 -> L3 -> joint4 -> end_effector`

| Link | Dimension | Description |
| :--- | :--- | :--- |
| `base_link` | 8 cm (0.08 m) | Base height from the working plane |
| `L1` | 12 cm (0.12 m) | Link 1 height (`joint1`: base rotation, Z-axis) |
| `L2` | 15 cm (0.15 m) | Segment connecting L1 to L3 (`joint2`: shoulder pitch, Y-axis) |
| `L3` | 9 cm (0.09 m) | Segment leading to end effector (`joint3`: elbow pitch, Y-axis) |
| `end_effector` | 6 cm (0.06 m) | Gripper tip segment (`joint4`: wrist pitch, Y-axis) |

All links include `<visual>`, `<collision>`, and `<inertial>` tags, and all 4 actuated joints are `revolute` joints limited to `[-1.5708, +1.5708]` rad.

## 3. Dependencies

Tested on **Ubuntu 22.04 LTS** with **ROS 2 Humble** and **Gazebo Sim 6 (Fortress)**.

~~~bash
sudo apt update && sudo apt install -y \
  ros-humble-robot-state-publisher \
  ros-humble-joint-state-publisher-gui \
  ros-humble-rviz2 \
  ros-humble-ros-gz \
  liburdfdom-tools \
  python3-tk \
  python3-serial
~~~

Grant serial port access (log out and back in after running):
~~~bash
sudo usermod -aG dialout $USER
~~~

## 4. Build Instructions

~~~bash
cd ~/arm_ws
colcon build
source install/setup.bash
~~~

## 5. Run Instructions

### A. Visualize URDF Only in RViz2
~~~bash
source ~/arm_ws/install/setup.bash
ros2 launch arm_description display.launch.py
~~~

### B. Synchronized Gazebo + RViz2 with Python Trajectory Publisher
Open 3 terminals (source `~/arm_ws/install/setup.bash` in each):

1. Launch Gazebo, RViz2, `robot_state_publisher`, and `ros_gz_bridge`:
~~~bash
ros2 launch arm_gazebo sim.launch.py
~~~
2. Start the trajectory controller node:
~~~bash
ros2 run arm_controller trajectory_to_gz
~~~
3. Run the automated Python trajectory publisher:
~~~bash
ros2 run arm_controller trajectory_publisher
~~~

### C. Full Pipeline (GUI Sliders -> Gazebo + RViz2 + Real Servos)
Open 4 terminals (source `~/arm_ws/install/setup.bash` in each):

1. Simulation (Gazebo + RViz2):
~~~bash
ros2 launch arm_gazebo sim.launch.py
~~~
2. Simulation Controller:
~~~bash
ros2 run arm_controller trajectory_to_gz
~~~
3. Hardware Bridge (Arduino connected on `/dev/ttyACM0`):
~~~bash
ros2 run arm_hardware_bridge serial_bridge --ros-args -p port:=/dev/ttyACM0 -p baudrate:=115200
~~~
*(To test without hardware connected, use `-p dry_run:=true`.)*

4. GUI Sliders Controller:
~~~bash
ros2 run arm_controller arm_gui
~~~

## 6. Hardware Transport & Message Format

* **Microcontroller:** Arduino Uno
* **Transport:** USB Serial using `pyserial` at `115200` baud (`8N1`).
* **Topic:** Subscribes to `/arm_controller/joint_trajectory` (`trajectory_msgs/msg/JointTrajectory`).
* **Angle Conversion & Clamping:** Joint angles in radians `[-1.5708, +1.5708]` are mapped to servo degrees `[0, 180]` using `deg = clamp(round(degrees(rad) + 90), 0, 180)`.
* **Message Format:** Newline-terminated ASCII CSV containing 4 integer servo angles:
~~~text
<angle1>,<angle2>,<angle3>,<angle4>\n
~~~
Example: `90,135,90,90\n` sets `joint1` to 90 deg, `joint2` to 135 deg, `joint3` to 90 deg, and `joint4` to 90 deg.

## 7. Wiring & Pin Mapping (Arduino Uno)

| Board Pin | Connects To |
| :--- | :--- |
| `D9` (PWM) | Servo 1 signal wire (`joint1` — Base rotation) |
| `D10` (PWM) | Servo 2 signal wire (`joint2` — Shoulder joint) |
| `D11` (PWM) | Servo 3 signal wire (`joint3` — Elbow joint, optional) |
| `D6` (PWM) | Servo 4 signal wire (`joint4` — Wrist joint, optional) |
| `GND` | Common ground shared with external 5V servo power supply |

> **Power Note:** Power the servo motors from a suitable external 5V DC power supply rather than the Arduino 5V pin, and connect the external supply `GND` to the Arduino `GND` (common ground).

## 8. Uploading the Firmware

1. Open `firmware/arm_servo_controller/arm_servo_controller.ino` in the **Arduino IDE**.
2. Select **Board:** `Arduino Uno` and the corresponding serial port.
3. Click **Upload**. All attached servos initialize to `90 deg` (neutral home position).
