# WeGoX: Multi-Modal Autonomous Ground Vehicle 🚗🤖

WeGoX is a low-cost, Arduino-based autonomous ground vehicle capable of operating in multiple modes without reprogramming. It introduces a **hardware-based real-time mode-switching interface**, making it accessible even to non-technical users.

📄 Based on research paper: :contentReference[oaicite:0]{index=0}

---

## 📌 Overview

Traditional Arduino robots are limited to a single behavior unless reprogrammed.  
**WeGoX solves this problem** by integrating multiple autonomous modes into one system, controlled via physical buttons and an LCD interface.

### 🔑 Key Features

- 🔄 Multi-mode autonomous operation
- 🎛️ Hardware-based mode switching (no laptop required)
- ⚡ Real-time responsiveness using non-blocking architecture
- 💸 Built using low-cost, easily available components

---

## ⚙️ Operating Modes

WeGoX supports **4 autonomous modes**:

### 1. Obstacle Avoidance
- Detects obstacles using ultrasonic sensor
- Performs intelligent escape (reverse + scan + turn)
- Uses servo-based directional scanning

### 2. Line Following
- Uses bottom IR sensors
- Follows a black line on a white surface
- Auto-corrects direction dynamically

### 3. Line Following + Obstacle Avoidance
- Combines line tracking with obstacle detection
- Performs bypass and reacquires line
- Includes timeout safety (2500 ms)

### 4. Object Following
- Tracks objects using IR + ultrasonic sensors
- Maintains a distance of **10–30 cm**
- Smooth forward/backward control

---

## 🧠 System Architecture

### Hardware Components

| Component        | Description                          |
|----------------|--------------------------------------|
| Arduino Uno     | Main controller                      |
| L298N Driver    | Motor control                        |
| HC-SR04         | Distance sensing                     |
| IR Sensors (×4) | Line + object detection              |
| SG90 Servo      | Sensor scanning                      |
| 16x2 LCD (I2C)  | Display interface                    |
| Push Buttons    | Mode control (NEXT / PREV)           |

---

### Software Design

The system is divided into **three layers**:

1. **Sensor Layer**
   - Handles ultrasonic & IR readings
   - Includes `safeDistance()` for reliability

2. **Mode Logic Layer**
   - Each mode = independent **non-blocking state machine**
   - Uses `millis()` instead of `delay()`

3. **Motor Control Layer**
   - Unified function:
     ```cpp
     rotateMotor(rightSpeed, leftSpeed);
     ```

---

## 🎮 Hardware Interface

### Mode Switching UI

- Two buttons:
  - `NEXT`
  - `PREV`
- 16x2 LCD shows current mode

### Interaction Flow

1. Browse modes using buttons  
2. Confirm mode  
3. Robot starts  
4. Press any button → stop + return to menu  

---

## 🔒 Safety Features

### Motor Lock System
- Motors remain **disabled until mode is confirmed**
- Prevents accidental movement

### Emergency Stop
- Any button press instantly stops the robot

---

## 🚀 Performance & Results

| Mode | Observation |
|------|------------|
| Obstacle Avoidance | Reliable navigation with smart turning |
| Line Following | Stable tracking at moderate speed |
| Line + Obstacle | Successful bypass and reacquisition |
| Object Following | Smooth tracking within 10–30 cm |
| Mode Switching | < 100 ms response time |

---

## ⚠️ Limitations

- Fixed-timing obstacle bypass (not adaptive)
- Ultrasonic sensor limitations (angle & minimum range)
- No PID control (yet)

---

## 🔮 Future Improvements

- PID-based line following
- Sensor fusion for better accuracy
- Wireless control & telemetry
- Advanced obstacle handling

---

## 🏗️ Contribution

This project introduces:

- ✅ Unified multi-behavior robot architecture  
- ✅ Hardware-only mode switching (no coding needed)  
- ✅ Real-time responsiveness using non-blocking logic  

---

## 🙌 Acknowledgments

Special thanks to the **Department of Cybersecurity & IoT** and project mentors for their support.

---

## 📚 References

- Arduino Uno Datasheet  
- ATmega328P Documentation  
- HC-SR04 Sensor Docs  
- L298N Driver Docs  
- HD44780 LCD Controller Docs  

---

## 👨‍💻 Authors

- Rohit Appadi  
- Karan Pandit  
- Mahesh Panda  
- Areen Pal  

---

## ⭐ Final Note

WeGoX demonstrates that **advanced multi-modal robotics can be built on simple hardware**, making it ideal for students, demos, and rapid prototyping.
