# Technical Project Report

## IoT-Based Accident Alert Prototype Using a Thin-Film Pressure Sensor and AWS Cloud

**Project type:** Academic team project · Cloud computing and edge computing

**Team members:** Mohammed Haris, Mohammed Thoufeeq Ali, Rasith A.

### Abstract

This system demonstrates a low-cost IoT workflow for detecting a possible high-pressure event and transmitting an alert remotely. An RP-S40-ST thin-film force-sensitive resistor and a 16-bit ADS1115 ADC provide measurements to an AI-Thinker ESP32-CAM. The controller samples ten ADC readings, derives the voltage and publishes JSON telemetry via secure MQTT to AWS IoT Core. An AWS IoT Rule invokes AWS Lambda, which classifies voltage readings using an empirical 2.5 V threshold. High-pressure events produce Telegram notifications, while normal events do not. CloudWatch Logs monitor cloud-side processing. The prototype has been demonstrated using manual pressure and cloud test inputs; no actual vehicle crash tests were carried out.

### Hardware and edge processing

The force-sensitive resistor changes resistance when pressure is applied. A voltage divider converts this variation to an analog voltage measured on ADS1115 A0. The ADC is powered at 3.3 V with a common ground. Its default I2C address is 0x48, with SDA connected to GPIO13 and SCL to GPIO14 of the ESP32-CAM. Firmware initializes the ADS1115 with the GAIN_ONE setting and averages ten samples. The voltage is calculated with the ADS1115 library conversion routine.

The ESP32-CAM publishes the device identifier, pressure ADC reading, voltage, threshold and status via Wi-Fi and MQTT/TLS. The legacy MQTT topic `esp32/ldr` remained in use so the existing AWS IoT Rule could receive the sensor telemetry.

![Prototype wiring](../images/hardware-prototype.jpg)

### Cloud processing and alert logic

AWS IoT Core accepts certificate-authenticated MQTT telemetry. An IoT Rule forwards the JSON payload to AWS Lambda. Lambda independently compares the voltage against 2.5 V and returns `accident_detected` as a Boolean value. For HIGH_PRESSURE, it makes an HTTPS request to Telegram's sendMessage method; NORMAL events generate no message. Telegram credentials are configured as Lambda environment variables, not source-code literals. CloudWatch Logs provide a record of the processing and notification outcome.

### Experimental observations

Representative measured values extracted from the project report and supplied screenshots:

| Test | Voltage (V) | Status |
| --- | ---: | --- |
| Released sensor, serial | 0.0013 | NORMAL |
| Pressed sensor, serial | 2.7070 | HIGH_PRESSURE |
| Pressed sensor, serial | 2.8055 | HIGH_PRESSURE |
| Serial Monitor | 3.2771 | HIGH_PRESSURE |
| Serial Monitor | 3.2688 | HIGH_PRESSURE |
| Serial Monitor | 2.0486 | NORMAL |
| AWS MQTT client | 0.9123 | NORMAL |
| AWS MQTT client | 3.3044 | HIGH_PRESSURE |
| Lambda test | 2.52 | HIGH_PRESSURE (Telegram sent) |
| Lambda test | 2.35 | NORMAL (no Telegram alert) |

The serial output and MQTT client demonstrate sensor acquisition and cloud message delivery. The Telegram screenshot shows alerts for several high-pressure samples. These are test observations, not a statistical validation of crash detection accuracy.

### Limitations

The chosen sensor is a force-sensitive resistor rather than a calibrated automotive crash sensor. The threshold is empirical, depends on sensor placement and the voltage-divider circuit, and is not a validated accident threshold. Real vehicle crashes, environmental performance and reliability have not been tested. Repeated notifications can occur while the pressure remains above the threshold.

### Future scope

- GPS-based latitude/longitude and map link in alerts.
- ESP32-CAM image capture and secure cloud storage (e.g. Amazon S3).
- Accelerometer/gyroscope integration and sensor fusion.
- Event latching, hysteresis, rate-limited notifications and further calibration.

### References

- Film Sensor Technology, RP-S40-ST force-sensing resistor product information: https://film-sensor.com/product/rp-s40-st/
- Texas Instruments, ADS1115 datasheet: https://www.ti.com/product/ADS1115
- Espressif Systems, ESP32 technical documentation: https://www.espressif.com/
- AWS IoT Core MQTT documentation: https://docs.aws.amazon.com/iot/latest/developerguide/mqtt.html
- AWS IoT Rules: https://docs.aws.amazon.com/iot/latest/developerguide/iot-rules.html
- AWS Lambda Developer Guide: https://docs.aws.amazon.com/lambda/latest/dg/welcome.html
- Telegram Bot API: https://core.telegram.org/bots/api

This public technical summary is adapted from the academic report and presentation. Student registration numbers and private cloud identifiers have been omitted.
