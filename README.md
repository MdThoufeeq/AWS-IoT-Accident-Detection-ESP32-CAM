# IoT-Based Accident Detection and Alert System Using ESP32-CAM and AWS

A cloud-connected proof-of-concept that uses a thin-film pressure sensor, ADS1115 ADC, ESP32-CAM, AWS IoT Core, AWS Lambda and Telegram to detect high-pressure events and send remote notifications.

![Assembled prototype](images/hardware-prototype.jpg)

## Project Overview

The prototype monitors pressure through a force-sensitive resistor. The ESP32-CAM acquires voltage measurements from an external 16-bit ADC, averages the readings and publishes JSON telemetry to AWS IoT Core over secure MQTT. AWS Lambda independently classifies the measurement against an experimentally selected 2.5 V threshold and sends a Telegram notification only for high-pressure events. CloudWatch Logs provides visibility into cloud processing.

This is an academic team project and a proof-of-concept using manual pressure tests, not a validated vehicle-crash detection or emergency response device.

## Objectives

- Interface a pressure sensor with the ESP32-CAM using an external ADC.
- Acquire and process analog sensor measurements using I2C.
- Transmit structured telemetry over MQTT with TLS authentication.
- Classify sensor events using an AWS Lambda function.
- Generate conditional Telegram alerts and monitor cloud-side processing.

## Key Features

- RP-S40-ST thin-film force-sensitive resistor and ADS1115 analog-to-digital conversion.
- Ten-sample averaging before each voltage measurement.
- Periodic JSON telemetry (approximately five seconds between publications, plus sampling/connection time).
- Secure MQTT connection to AWS IoT Core on port 8883.
- Threshold-based classification at the edge and in AWS Lambda.
- Telegram alert for HIGH_PRESSURE; no alert for NORMAL.
- Serial Monitor, AWS IoT MQTT test client and Telegram evidence.

## Technologies Used

| Category | Technologies |
| --- | --- |
| Embedded hardware | AI-Thinker ESP32-CAM, ADS1115, RP-S40-ST pressure sensor, FTDI USB-to-UART |
| Firmware | Arduino IDE, C++, I2C, ArduinoJson, PubSubClient, Adafruit ADS1X15 |
| Cloud | AWS IoT Core, AWS IoT Rules, AWS Lambda, AWS CloudWatch |
| Communication | Wi-Fi, MQTT over TLS, HTTPS |
| Notification | Telegram Bot API, Python standard library |

## System Architecture

```text
RP-S40-ST thin-film pressure sensor
              |
        Voltage divider
              |
          ADS1115 (A0)
              | I2C
          ESP32-CAM
              | Wi-Fi / MQTT over TLS
          AWS IoT Core
              | IoT Rule
          AWS Lambda
              |
              +--> CloudWatch Logs
              |
              +--> HIGH_PRESSURE --> Telegram Bot alert
              |
              +--> NORMAL --------> No alert
```

## Hardware Components and Connections

| Component | Connection / purpose |
| --- | --- |
| RP-S40-ST pressure sensor | Voltage-divider output to ADS1115 A0 |
| ADS1115 | VDD to 3.3 V, GND to common ground |
| ADS1115 SDA | ESP32-CAM GPIO13 |
| ADS1115 SCL | ESP32-CAM GPIO14 |
| ADS1115 address | 0x48 (default) |
| ESP32-CAM AI-Thinker | Controller; use an appropriate regulated supply |
| FTDI USB-to-UART adapter | Firmware programming and serial monitoring |

The sensor and fixed resistor form a voltage divider. Keep the ADC input within its supply and permitted input range; the firmware selects the ADS1115 gain setting GAIN_ONE. The onboard camera is not used for accident image capture in this implementation.

## Working Principle

1. ADS1115 samples the pressure-sensitive voltage on channel A0.
2. ESP32-CAM averages ten ADC measurements and converts the ADC value to volts.
3. The firmware compares the voltage with the 2.5 V threshold.
4. It publishes a JSON payload using the existing MQTT topic `esp32/ldr` (retained from the initial LDR validation).
5. An AWS IoT Rule forwards the message to AWS Lambda.
6. Lambda repeats the classification and sends a Telegram notification for high pressure.

| Measured voltage | Classification | Telegram notification |
| --- | --- | --- |
| Below 2.5 V | NORMAL | No |
| At or above 2.5 V | HIGH_PRESSURE | Yes |

### Example MQTT Payload

```json
{
  "device": "ESP32CAM_ACCIDENT",
  "pressure_adc": 26435,
  "pressure_voltage": 3.3044,
  "threshold": 2.5,
  "status": "HIGH_PRESSURE"
}
```

## Experimental Results

The following observations were recorded during manual pressure tests. The electronic and cloud workflow was demonstrated; no vehicle crash or road trial was conducted.

| Test / observation | Voltage | Classification |
| --- | ---: | --- |
| Released sensor | 0.0013 V | NORMAL |
| Pressed sensor | 2.8055 V | HIGH_PRESSURE |
| Serial Monitor | 3.2771 V | HIGH_PRESSURE |
| Serial Monitor | 2.0486 V | NORMAL |
| AWS IoT MQTT | 0.9123 V | NORMAL |
| AWS IoT MQTT | 3.3044 V | HIGH_PRESSURE |

The Lambda conditional notification tests also confirmed that a high-pressure event generated an alert, whereas a normal event did not.

### Serial Monitor Output

![Serial Monitor — pressure readings](images/serial-monitor-high-normal.png)

[Additional serial readings](images/serial-monitor-readings.png)

### AWS IoT Core MQTT Test Client

![AWS MQTT — normal pressure](images/aws-mqtt-normal.png)

![AWS MQTT — high pressure](images/aws-mqtt-high-pressure.png)

### Telegram Alert

![Telegram high-pressure alert](images/telegram-high-pressure-alert.png)

Screenshots are cropped to remove account and unrelated interface details. Measurement values and alert text are original test evidence.

## Repository Structure

```text
AWS-IoT-Accident-Detection-ESP32-CAM/
├── README.md
├── .gitignore
├── src/
│   ├── Final_Code/
│   │   ├── Final_Code.ino
│   │   └── secrets.example.h
│   └── aws/
│       ├── lambda_function.py
│       ├── test_lambda_function.py
│       └── events/
│           ├── normal.json
│           └── high_pressure.json
├── documentation/
│   ├── Project_Report.md
│   └── Setup_Guide.md
└── images/
    ├── hardware-prototype.jpg
    ├── serial-monitor-readings.png
    ├── serial-monitor-high-normal.png
    ├── aws-mqtt-normal.png
    ├── aws-mqtt-high-pressure.png
    └── telegram-high-pressure-alert.png
```

## Setup and Testing

See the [setup guide](documentation/Setup_Guide.md) for firmware, AWS IoT Core, Lambda, MQTT, Telegram and offline testing instructions. Read the [technical project report](documentation/Project_Report.md) for design, test observations and limitations.

The original Arduino firmware is included with the external `secrets.h` dependency. A placeholder example is supplied, but private Wi-Fi credentials, AWS endpoint/certificate/key files and Telegram credentials are intentionally excluded. The public Lambda copy uses environment variables and avoids logging Telegram response content or exception strings. Actual AWS resources are not created or modified by any repository file.

## Limitations and Future Work

- The 2.5 V threshold is an empirical prototype setting, not a universally calibrated automotive threshold.
- The pressure sensor is not a production-grade crash sensor.
- Continuous high pressure may cause repeated alerts. Hysteresis, event latching and notification cooldown are future improvements.
- GPS location sharing, camera-based evidence capture, accelerometer and gyroscope integration are future work, not completed features of this version.
- Further calibration and controlled testing are required before considering any safety-critical use.

## Project Type

Academic IoT/cloud computing prototype.


## Authors / Team Members

- Mohammed Haris
- Mohammed Thoufeeq Ali ([GitHub](https://github.com/MdThoufeeq))
- Rasith A

B. S. Abdur Rahman Crescent Institute of Science and Technology, Chennai.

## Project Status

**Completed prototype** (pressure measurement, secure MQTT transmission, cloud classification and Telegram alerting demonstrated). GPS and photograph capture are future extensions.
