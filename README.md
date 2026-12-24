# Mini Self-Driving Car

A low-cost autonomous car that follows a lane using a camera, built with ROS 2, Gazebo and an ESP32.

![Demo](media/demo.gif)

## Why I built this
Last semester, I was introduced to ROS in my RIS Lab course. I wanted to apply it in a hardware project of my own, and try out Gazebo as a new simulation tool along the way. I chose a car because I've always been fascinated by autonomous driving.

## Current status
- [x] Car model (URDF/xacro) and test track in Gazebo
- [x] Camera-based lane following (OpenCV + proportional steering)
- [ ] Real car: ESP32 + TB6612 motor driver + micro-ROS
- [ ] Obstacle stop with ultrasonic sensor
- [ ] Stop sign detection (YOLO)

## How it works
camera image → region of interest → grayscale → threshold (find tape) → lane centre → steering error → P-controller → /cmd_vel → wheels

The node analyzes each camera frame and focuses on a region of interest where the lane is visible. It converts that region to grayscale and uses a threshold to decide which pixels belong to the tape. Once the lane lines are found, it calculates the centre of the lane and how far the car is from it (the steering error). A P-controller turns this error into a steering command, which is sent on `/cmd_vel` to control the car's speed and turning.

## Tech stack
- ROS 2 Jazzy, Gazebo Harmonic (Ubuntu 24.04 VM on Apple Silicon)
- Python, OpenCV

## Hardware
- 2WD chassis kit (TT motors, wheels, caster, battery box)
- ESP32 + ESP32-S3 CAM
- TB6612FNG motor driver
- HC-SR04 ultrasonic sensor
- LM393 speed sensors (wheel encoders)
- 4x AA rechargeable batteries + USB power bank

Total cost of new parts: about €35.

## Run the simulation
```bash
cd ~/car_ws && colcon build
source install/setup.bash
ros2 launch mini_car_description sim.launch.py
# new terminal:
ros2 run mini_car_control lane_follower
```

## Problems I ran into
- **Gazebo crashed in the VM:** since I run Ubuntu in a VM on a Mac, Gazebo's default renderer kept crashing. I fixed this by switching to the ogre renderer.
- **The car kept spinning on its own:** the wheels' cylinder collision shapes made the physics unstable. Using sphere collision shapes for the wheels fixed it.
- **The lane wasn't detected:** the region of interest started too low in the image, below where the lane lines appeared. Moving it higher solved it.

## Next steps
Build the real car and run the same lane follower on it.

## Author
Zoya Hammad – Robotics & Intelligent Systems, Constructor University Bremen
[LinkedIn](https://www.linkedin.com/in/zoya-hammad-5194812a6/)