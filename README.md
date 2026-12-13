# Smart House System

ESP32 IoT system that automates home appliances based on weather and environmental conditions.

## What it does
- Closes windows and retracts clotheslines automatically when rain is detected
- Activates a cooling fan when the temperature gets too hot (>27°C)
- Turns on a heater (bulb) when the temperature gets too cold (<24°C)
- Provides visual temperature feedback using Red, Green, and Orange LEDs
- Monitors live sensor data and allows manual override remotely via a smartphone

## How it works
Sensors constantly read rain, ambient light, and temperature. The ESP32 processes this data using specific thresholds and hysteresis (a 1°C gap to prevent rapid switching). It then physically operates servo motors for the window/clothesline and triggers a relay module for the fan/heater. All data is pushed to the Blynk IoT dashboard over Wi-Fi.

## Hardware Used
- ESP32 Microcontroller (with built-in Wi-Fi)
- YL-83 Rain Sensor
- LDR (Light Dependent Resistor)
- DHT11 Temperature and Humidity Sensor
- SG90 Servo Motors (2x)
- 2-Channel Relay Module
- Green, Orange, and Red LEDs
- C++

## Software Used
- Arduino IDE / VS Code (PlatformIO)
- Blynk IoT Platform

## How to run
1. Open the project in Arduino IDE or VS Code
2. Select the ESP32 board (e.g. NodeMCU-32S) and the correct COM port
3. Enter your Wi-Fi credentials and Blynk Auth Token in the code
4. Upload the code to the ESP32
5. Connect the sensors, servos, relays, and LEDs according to the wiring diagram
6. Open the Blynk app on your phone to monitor and control the system
