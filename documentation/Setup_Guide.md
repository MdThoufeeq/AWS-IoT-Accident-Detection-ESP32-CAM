# Setup Guide

## 1. Requirements

Arduino IDE with the Espressif ESP32 board package (AI Thinker ESP32-CAM board), and these libraries:

- Adafruit ADS1X15
- PubSubClient
- ArduinoJson

The firmware also uses the ESP32 core WiFi, WiFiClientSecure and Wire libraries. A correctly wired pressure sensor voltage divider, ADS1115, suitable regulated supply and USB-to-UART programmer are required.

## 2. Configure AWS IoT Core

Use an AWS account you control. Create/configure an IoT Thing, device certificate and private key, and obtain the AWS IoT data endpoint and the required root CA certificate. Restrict the IoT policy to the intended client and topic. The original test used client ID `ESP32CAM_LDR` and topic `esp32/ldr`; keep the IoT Rule, policy and firmware consistent if you change either value.

Never publish actual credentials or keys. AWS resources may incur charges; check current billing and free-tier limits before creating resources.

## 3. Firmware

Open `src/Final_Code/Final_Code.ino`. Copy `secrets.example.h` to `secrets.h` locally and replace the placeholder values with your own Wi-Fi configuration, IoT endpoint, trusted CA, device certificate and private key. The local header is ignored by Git.

Select the AI Thinker ESP32-CAM board and the correct serial port. Use the appropriate programming-mode wiring for your board and USB-to-UART adapter. Upload the sketch, return the board to normal boot mode and open Serial Monitor at 115200 baud.

## 4. AWS Lambda and Telegram

Deploy `src/aws/lambda_function.py` to a Python Lambda function with handler `lambda_function.lambda_handler`. Configure the Lambda's two environment variables:

- `TELEGRAM_BOT_TOKEN`
- `TELEGRAM_CHAT_ID`

Use only your own bot and destination chat. Do not commit values to the repository. Use an appropriately restricted execution role for logging and configure an IoT Rule on the same topic (for example, SQL `SELECT * FROM 'esp32/ldr'`) with the Lambda action and required invoke permission.

The sample test events are in `src/aws/events/`. The high-pressure event will send a real Telegram message if you run it against a live configured Lambda; run only with your own approved test destination. The normal event should not send one.

## 5. Verify the workflow

- Subscribe to the configured topic using the AWS IoT MQTT test client.
- Observe serial ADC readings, JSON publishing and cloud MQTT messages.
- Apply and release manual pressure; verify the two threshold states.
- Check Lambda logs and conditional Telegram delivery.

For offline unit tests of the public Lambda code (no credentials or network requests):

```bash
cd src/aws
python -m unittest -v test_lambda_function
```

The unit tests use fabricated input and mock the Telegram function. They do not replace real hardware or cloud testing.

## 6. Security notes

Keep Wi-Fi passwords, private keys, device certificates, tokens, AWS account identifiers and chat IDs private. Do not upload real cloud console credentials or live configuration. Do not use this academic prototype as a certified automotive safety system.
