# Project Submission

## 1. Team details

- **Team name:GLITCH**
- **Team leader:ABHINAND PJ**
- **Team members:KRISHNAVENI SP**
- **College / institution:CUSAT**
- **Contact email or phone (team leader):7012813328**

## 2. Project overview

- **Project title:Funny esp32 based running plant bot named as kunjontemon**
- **Problem statement:People walk into walls, robots bump into everything, and rain surprises everyone! Our mission is to build a smart robot that can detect obstacles, sense rain, move safely, and even talk when something happens, because why should humans have all the fun?**
- **Proposed solution:We propose SmartSense, an ESP32-powered smart robot that can see trouble coming (well, almost! ). Using ultrasonic sensors, it detects obstacles and controls its motors to navigate safely. A rain sensor detects water, while the speaker announces what's happening through funny voice messages. It brings together sensing, movement, and talking in one little robot — because even robots deserve a voice!**
- **Who benefits from this project? the plant community**
- KUNJONTEMON – Smart Voice-Assisted Autonomous Robot

Project Description

KUNJONTEMON is an innovative smart robotic vehicle developed using an ESP32 microcontroller. The main objective of this project is to create an autonomous robot that can detect obstacles, identify rain or water, move automatically, and communicate with people through voice announcements.

The robot uses ultrasonic sensors to detect obstacles in its surroundings. When an obstacle is detected, the ESP32 processes the sensor information and controls the motors through an L298N motor driver to stop or change direction, helping the robot avoid collisions.

Another important feature of KUNJONTEMON is its rain detection system. A rain sensor detects water droplets and sends signals to the ESP32. When rain is detected, the robot automatically plays a recorded voice announcement through its speaker. For example, it can say "NIGESHHH! VELLAM!" to alert people about water or rainfall.

The voice announcement system uses a microSD card to store audio recordings, while an I2S audio amplifier and speaker reproduce the recorded messages. Different audio files can be programmed for different sensor conditions, making the robot more interactive and entertaining.

The complete robot is built using an ESP32 development board, ultrasonic sensors, a rain sensor, an L298N motor driver, DC geared motors, an SD card module, an I2S audio amplifier, a speaker, a battery and a robotic chassis.

How It Works

When the robot is switched on, the ESP32 initializes all the connected sensors, motors and audio components. The ultrasonic sensors continuously measure the distance between the robot and nearby objects. If an obstacle is detected within the programmed distance, the ESP32 sends commands to the motor driver to stop or change the robot's direction.

At the same time, the rain sensor monitors its sensing surface. When water droplets are detected, the sensor sends a signal to the ESP32. The controller then accesses the corresponding audio file from the SD card and plays the recorded announcement through the speaker.

The robot combines automatic movement, environmental sensing and voice communication into one integrated system.

How It Is Produced

The project is developed by first assembling the robotic chassis and attaching the DC motors and wheels. The L298N motor driver is connected to the motors and ESP32 to control movement. Ultrasonic sensors are mounted on the robot to detect obstacles, and a rain sensor is installed to identify water droplets.

Next, the SD card module and I2S audio amplifier are connected to the ESP32. Recorded voice messages are stored on the microSD card. The Arduino IDE is used to develop and upload the program that connects all the components and controls their operation.

Finally, each component is tested separately before integrating the complete system. The robot is tested for obstacle detection, automatic movement, rain detection and voice announcements.

Main Features

- Automatic obstacle detection and avoidance.
- Rain and water detection.
- Voice announcements based on sensor inputs.
- Automatic motor control.
- Recorded audio playback using an SD card.
- Real-time sensor monitoring.
- Interactive voice-based communication.

## 3. Technical details

- **Hardware / components used:esp 32,ultrasonic sensors,oled display,rain sensor,speaker,amplifie module,sd card with module,gear motoes,motor driver**
- **Software / programming languages / frameworks used:arduino ide,c++,esp 32 arduino framework,spi library,sd library,i2c audio library**
- **Sensors, boards, or modules used:**
- **Communication protocols / connectivity (if any):**

## 4. Implementation

The ESP32 acts as the main controller of the robot.
Ultrasonic sensors continuously measure the distance to nearby obstacles.
When an obstacle is detected, the ESP32 processes the readings and controls the motors through the L298N motor driver.
The rain sensor detects the presence of water.
When rain is detected, the ESP32 triggers a corresponding recorded voice announcement.
Audio files stored on the micro SD card are played through the speaker.
All components work together to make the robot interactive and responsive to its surroundings.
## 5. Setup and usage

ESP32 development board
Ultrasonic sensors
Rain sensor
L298N motor driver
DC motors and wheels
Speaker and micro SD card module
Battery supply
Arduino IDE and required libraries

## 6. Demo

<img width="600" height="800" alt="5" src="https://github.com/user-attachments/assets/881b6681-fd91-4cf2-9b36-5487233a3463" />
<img width="750" height="512" alt="ckt" src="https://github.com/user-attachments/assets/a5c8c7b3-f288-4b01-95a2-7724cbe92a96" />
<img width="600" height="800" alt="3" src="https://github.com/user-attachments/assets/6012465a-fd29-4389-9d18-4d6db9de6965" />
<img width="1440" height="1080" alt="WhatsApp Image 2026-11-29 at 3 12 04 AM" src="https://github.com/user-attachments/assets/d4872b72-3718-4032-aa1e-675319136125" />

https://github.com/user-attachments/assets/4b6bff9a-16a5-4322-9b0c-9cc96776e9f7


https://github.com/user-attachments/assets/b2a8b1e4-dfab-4539-b7f6-12947f2ecad8


https://github.com/user-attachments/assets/82277a5d-0a7a-4ca0-a875-9e43e1807eba


## 7. Challenges and future improvements

- **Challenges faced:The biggest challenge we faced was getting the audio system to work properly with the ESP32. Playing recorded voice messages from the SD card was difficult due to issues with audio file reading, I2S configuration, and speaker output. Sometimes the audio would not play, even when the sensors detected something correctly.
We spent a lot of time debugging the audio code, checking connections, configuring libraries, and synchronizing audio playback with sensor detection.**
- **How you addressed them:
 Audio File Issues: Checked the WAV file format, file names, and SD card paths to ensure the ESP32 could read them correctly.
I2S Configuration: Carefully adjusted the I2S pins, sample rate, and audio settings.
Speaker Problems: Checked speaker wiring, connections, and audio output compatibility.
Library Compatibility: Tested and corrected the audio libraries to work with the ESP32.
Sensor and Audio Synchronization: Improved the program logic so that audio announcements play when the corresponding sensor detects something.
Repeated Testing: Tested each component separately before combining everything into one program.**
- **What would you improve next? make it ai based and more accurate**

## 8. Credits and references

We would like to thank:
BotJungle 2.0 Buildathon organizers for providing this opportunity.
Our mentors and supporters for their guidance.
The Arduino and ESP32 developer communities for their open-source resources.
Our team members for their teamwork, creativity, and continuous efforts.
Espressif ESP32 Official Documentation⁠.
Arduino Official Reference⁠.
ESP32 Arduino Core Installation Guide⁠.
ESP32 Libraries and API Documentation⁠.
ESP32 SD Card Library⁠.
ESP32 Arduino GitHub Repository⁠.
HC-SR04 Ultrasonic Sensor Datasheet.
L298N Motor Driver Datasheet.

## 9. Declaration

We hereby declare that this project, SmartSense ESP32-Based Autonomous Rain Detection and Voice-Assisted Obstacle Avoidance Robot, is our team's original work, developed as part of the BotJungle 2.0 Buildathon.
We confirm that all third-party libraries, resources, and materials used in this project have been appropriately credited in the references section. We take responsibility for the authenticity of our submission.

- **Team leader name:Abhinand pj**
- **Date:28/11/26**
