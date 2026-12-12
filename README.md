# Smart Vehicle Fire Detection and Automated Emergency Response System

An Arduino-based prototype that monitors smoke, flame, and temperature readings and demonstrates an automated response sequence for a vehicle fire scenario.

> **Prototype notice:** This is an academic bench-scale demonstration, not a certified vehicle safety product. Do not connect it to a real vehicle’s propulsion, braking, or passenger-door systems.

## Project overview

Vehicle fires can develop before a driver or passenger notices smoke or heat. This project demonstrates how an embedded system can combine multiple sensor inputs with local alarms and location-based messaging.

The v16 firmware is designed for an Arduino Uno or Nano based on the ATmega328P. It reads an MQ-2 smoke sensor, a flame sensor, and a DHT11 temperature sensor. If any one reading exceeds its configured threshold, the prototype sounds a buzzer, lowers the PWM command to a model motor driver, moves a servo that represents an emergency exit, and sends an SMS. GPS coordinates are included when a valid fix is available.

The project demonstrates sensor integration, threshold-based control, serial communication, and coordinated emergency responses on a small prototype.

## Key features

- **Smoke, flame, and temperature monitoring** through three sensor inputs.
- **Independent trigger logic:** any one sensor crossing its configured threshold starts the alert sequence.
- **Audible and visual alerts** through a buzzer and 16×2 I2C LCD.
- **Model response outputs:** reduced PWM command to a motor driver and servo movement from 0° to 90°.
- **GPS and GSM messaging:** reads GPS location data and sends an SMS through a GSM module.
- **Latched emergency state:** the alert remains active until the board is reset.

## System operation

1. The firmware initializes the LCD, DHT11, servo, buzzer, motor-driver pins, and GSM serial connection.
2. A 10-second software countdown is shown during start-up.
3. The main loop reads the MQ-2 analog value, flame-sensor analog value, and DHT11 temperature.
4. The readings are compared against the configured thresholds. Any single threshold crossing triggers the response.
5. The buzzer activates, the motor-driver PWM command is reduced, and the servo moves to the configured exit position.
6. The firmware listens for a valid GPS RMC sentence for up to five seconds, formats latitude and longitude, and sends an SMS. If GPS coordinates are unavailable, the message reports that GPS is unavailable.
7. The alert remains active until a manual reset.

## v16 trigger values

| Input | Trigger condition | Configured value |
|---|---|---:|
| MQ-2 smoke sensor | Analog reading greater than threshold | 100 |
| Flame sensor | Analog reading greater than threshold | 46 |
| DHT11 temperature | Temperature greater than threshold | 40 °C |

These are prototype settings from the v16 firmware, not universal fire-safety limits. Sensor readings vary with the module, wiring, environment, and calibration. Validate the thresholds on the specific test setup; do not rely on them for real-world fire protection. The 10-second countdown is a software delay and does not establish that the MQ-2 sensor has completed its required conditioning or stabilization.

## Hardware

| Component | Role |
|---|---|
| Arduino Uno or Nano, ATmega328P | Reads sensors and coordinates outputs |
| MQ-2 smoke/gas sensor | Provides an analog smoke/gas reading |
| Flame sensor module | Provides an analog flame-related reading |
| DHT11 | Provides the temperature reading |
| 16×2 LCD with I2C backpack | Displays readings and status |
| Buzzer | Provides an audible alert |
| Servo motor | Represents an emergency-exit actuator |
| L298N or compatible motor driver and small DC motor | Demonstrates a reduced motor command |
| NEO-6M GPS module | Supplies GPS data |
| SIM800-series GSM module | Sends the SMS alert |
| Breadboard, jumper wires, and suitable power supplies | Prototype assembly and power |

## Firmware pin map

| Signal | Arduino pin |
|---|---|
| MQ-2 analog output | A0 |
| Flame sensor analog output | A1 |
| DHT11 data | A2 |
| Buzzer | D4 |
| Motor-driver enable / PWM | D5 |
| Motor-driver direction | D6 |
| GSM software-serial RX / TX | D7 / D8 |
| Servo signal | D9 |
| GPS software-serial RX / TX | D10 / D11 |
| LCD I2C | SDA / SCL pins for the selected board |

Check each module’s labels before wiring. Connect serial lines according to the module pin labels, crossing TX and RX between the Arduino and module. Confirm each module’s voltage and current requirements. Use a suitable regulated supply for the GSM module; do not assume the Arduino 5 V pin can power it.

## Firmware and setup

The firmware file is `firmware/SmartFireDetection_v16.ino`. It uses the Arduino libraries Servo, Wire, LiquidCrystal_I2C, SoftwareSerial, and DHT.

1. Open the firmware in the Arduino IDE.
2. Install the required libraries if they are not already available.
3. Select the matching Arduino Uno or Nano board and connected serial port.
4. Review the pin map, LCD address, sensor thresholds, and contact-number placeholder.
5. Compile the sketch and resolve any board or library issues.
6. Upload it and check the Serial Monitor at 9600 baud.
7. Test the sensors and outputs individually on the model setup.
8. Test GPS where the receiver can obtain a fix. Test SMS only with a valid SIM, suitable power, network coverage, and a contact number you control.

The firmware contains a placeholder contact number. Keep it as a placeholder in the public repository; do not commit a personal phone number.

## Limitations

- Thresholds are fixed constants and are not presented as calibrated or certified values.
- If the DHT11 read fails, the firmware returns 0.0; it does not report a separate sensor-fault condition.
- A single threshold crossing triggers the response; this version has no confirmation window or sensor-fusion check.
- SMS delivery depends on a working GSM network and valid SIM.
- GPS coordinates may be unavailable indoors or before the receiver obtains a fix.
- The alert stays active until reset; there is no acknowledgement or recovery workflow in this version.
- The servo and motor driver demonstrate outputs on a model and do not safely control a real vehicle.
- The prototype has no fire-suppression hardware, vehicle-grade enclosure, or safety certification.

## Future work

- Calibrate and document sensor behavior under controlled test conditions.
- Add sensor-fault detection, debouncing, and a tested false-alarm strategy.
- Add status logging and a non-blocking emergency state machine.
- Improve GPS/GSM response handling and report delivery status.
- Add a wiring diagram, test record, and demonstration media.
- Seek independent safety review before considering any real-vehicle application.

## Project attribution

Academic project by SoC SS 06 (Batch-09), Vel Tech Rangarajan Dr. Sagunthala R&D Institute of Science and Technology.
