# Weather-Dependent Smart House

ESP32 IoT system that automates home windows and clotheslines based on weather.

## What it does
- Closes windows and retracts clothesline when rain is detected
- Opens windows when weather is clear
- Monitors light and temperature in real-time

## How it works
Sensors read rain, light and temperature. ESP32 decides to open/close windows and move the clothesline using servo motors.

## Hardware Used
- ESP32
- Rain sensor
- LDR light sensor
- DHT11 temperature sensor
- Servo motors
- C++

## How to run
1. Open project in Arduino IDE
2. Select ESP32 board
3. Upload code
4. Connect sensors as per wiring
