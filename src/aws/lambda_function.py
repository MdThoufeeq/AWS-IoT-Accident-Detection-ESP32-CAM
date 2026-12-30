import json
import os
import urllib.parse
import urllib.request

# Pressure threshold from our calibration
PRESSURE_THRESHOLD = 2.5

# Telegram configuration from Lambda environment variables
TELEGRAM_BOT_TOKEN = os.environ["TELEGRAM_BOT_TOKEN"]
TELEGRAM_CHAT_ID = os.environ["TELEGRAM_CHAT_ID"]


def send_telegram_message(message):
    """Send a message to the Telegram bot."""

    url = f"https://api.telegram.org/bot{TELEGRAM_BOT_TOKEN}/sendMessage"

    data = urllib.parse.urlencode({
        "chat_id": TELEGRAM_CHAT_ID,
        "text": message
    }).encode("utf-8")

    request = urllib.request.Request(
        url,
        data=data,
        method="POST"
    )

    with urllib.request.urlopen(request, timeout=10) as response:
        response_data = response.read().decode("utf-8")
        return json.loads(response_data)


def lambda_handler(event, context):

    print("Received event:")
    print(json.dumps(event))

    # Read pressure voltage sent by ESP32-CAM
    pressure_voltage = float(event.get("pressure_voltage", 0))

    # Read ADC value if available
    pressure_adc = int(event.get("pressure_adc", 0))

    # Determine accident status
    if pressure_voltage >= PRESSURE_THRESHOLD:
        status = "HIGH_PRESSURE"
        accident_detected = True
    else:
        status = "NORMAL"
        accident_detected = False

    # Result
    result = {
        "device": event.get("device", "ESP32CAM_ACCIDENT"),
        "pressure_adc": pressure_adc,
        "pressure_voltage": pressure_voltage,
        "threshold": PRESSURE_THRESHOLD,
        "status": status,
        "accident_detected": accident_detected
    }

    print("Processed result:")
    print(json.dumps(result))

    # Send Telegram alert ONLY when high pressure is detected
    if status == "HIGH_PRESSURE":

        telegram_message = (
            "🚨 ACCIDENT ALERT!\n\n"
            f"Device: {result['device']}\n"
            f"Pressure: {pressure_voltage:.2f} V\n"
            f"ADC Value: {pressure_adc}\n"
            f"Threshold: {PRESSURE_THRESHOLD:.2f} V\n"
            "Status: HIGH PRESSURE"
        )

        try:
            telegram_result = send_telegram_message(telegram_message)

            print("Telegram alert sent:")
            print("Telegram API OK:", bool(telegram_result.get("ok")))

        except Exception as error:
            print("Failed to send Telegram alert:")
            print(type(error).__name__)

    else:
        print("Normal pressure - No Telegram alert sent.")

    return result
