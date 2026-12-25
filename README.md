# Mini Self-Driving Car

A low-cost autonomous car that follows a lane using a camera, built with ROS 2, Gazebo and an ESP32. It started as a simulation and is now a real robot car with Wi-Fi control and obstacle detection.

![Demo](media/demo.gif)

## Why I built this
Last semester, I was introduced to ROS in my RIS Lab course. I wanted to apply it in a hardware project of my own, and try out Gazebo as a new simulation tool along the way. I chose a car because I've always been fascinated by autonomous driving.

## Current status
- [x] Car model (URDF/xacro) and test track in Gazebo
- [x] Camera-based lane following in simulation (OpenCV + proportional steering)
- [x] Real car: ESP32 + TB6612 motor driver, Wi-Fi remote control
- [x] Obstacle stop with ultrasonic sensor (HC-SR04)
- [ ] Wheel speed sensors (LM393) for driving straight
- [ ] ESP32 connected to ROS 2 (micro-ROS)
- [ ] Camera lane following on the real car
- [ ] Stop sign detection (YOLO)

## How it works

### Simulation
camera image → region of interest → grayscale → threshold (find tape) → lane centre → steering error → P-controller → /cmd_vel → wheels

The node analyzes each camera frame and focuses on a region of interest where the lane is visible. It converts that region to grayscale and uses a threshold to decide which pixels belong to the tape. Once the lane lines are found, it calculates the centre of the lane and how far the car is from it (the steering error). A P-controller turns this error into a steering command, which is sent on `/cmd_vel` to control the car's speed and turning.

### Real car
phone/laptop → Wi-Fi → ESP32 web server → TB6612 motor driver → motors
HC-SR04 distance sensor → ESP32 → blocks "forward" when an obstacle is closer than 15 cm

The ESP32 creates its own Wi-Fi network and serves a small control page with buttons (or arrow keys). While a button is held, the page sends a command every 100 ms. The ESP32 drives the two motors through the TB6612 using PWM for speed and two direction pins per motor. Two safety features run on the car itself:
- **Obstacle stop:** the ultrasonic sensor measures the distance ~16 times per second, and driving forward is blocked when something is too close. Reversing and turning still work.
- **Watchdog:** if no command arrives for 400 ms (button released or connection lost), the car stops.

## Tech stack
- ROS 2 Jazzy, Gazebo Harmonic (Ubuntu 24.04 VM on Apple Silicon)
- Python, OpenCV
- ESP32 firmware in C++ (Arduino framework), built-in web server

## Hardware
- 2WD chassis kit (TT motors, wheels, caster, battery box)
- ESP32 + ESP32-S3 CAM
- TB6612FNG motor driver
- HC-SR04 ultrasonic sensor (with a 1 kΩ / 2.2 kΩ voltage divider on the echo pin)
- LM393 speed sensors (wheel encoders)
- 4x AA rechargeable batteries for the motors + USB power bank for the ESP32 (separate supplies so motor spikes can't reset the ESP32)

Total cost of new parts: about €35.

## Repository structure
- `src/` – ROS 2 packages (car model, simulation world, lane follower)
- `firmware/` – ESP32 code
  - `motor_test` – spins each motor forward/backward to test the wiring
  - `distance_test` – prints the HC-SR04 distance to the serial monitor
  - `wifi_drive` – Wi-Fi remote control with obstacle stop and watchdog
- `media/` – demo GIFs and photos

## Run the simulation
```bash
cd ~/car_ws && colcon build
source install/setup.bash
ros2 launch mini_car_description sim.launch.py
# new terminal:
ros2 run mini_car_control lane_follower
```

## Drive the real car
1. Upload `firmware/wifi_drive` to the ESP32 with the Arduino IDE (board: ESP32 Dev Module)
2. Power the ESP32 from the power bank and switch on the motor batteries
3. Connect your phone to the Wi-Fi network **MiniCar** and open `http://192.168.4.1`
4. Hold the arrow buttons to drive

## Problems I ran into

### Simulation
- **Gazebo crashed in the VM:** since I run Ubuntu in a VM on a Mac, Gazebo's default renderer kept crashing. I fixed this by switching to the ogre renderer.
- **The car kept spinning on its own:** the wheels' cylinder collision shapes made the physics unstable. Using sphere collision shapes for the wheels fixed it.
- **The lane wasn't detected:** the region of interest started too low in the image, below where the lane lines appeared. Moving it higher solved it.

### Real car
![Real car](media/real_car.jpg)
- **Motors worked, then randomly stopped:** the motor driver's header pins were soldered the wrong way round, so only the short ends sat in the breadboard and barely made contact. Resoldering a new board with the long pins down fixed it.
- **One wheel struggled on the floor:** motors held only by zip ties twist under the car's weight, so the wheel tilts and rubs. A rigid screw mount helped fix.

## Next steps
- Wheel speed sensors so the car drives straight (closed-loop speed control)
- Stream the ESP32-S3 CAM to the laptop and connect the car to ROS 2
- Run the same lane follower from the simulation on the real car

## Author
Zoya Hammad – Robotics & Intelligent Systems, Constructor University Bremen
[LinkedIn](https://www.linkedin.com/in/zoya-hammad-5194812a6/)
