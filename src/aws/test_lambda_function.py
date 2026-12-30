"""Offline tests: no real bot, AWS account or network required."""
import importlib
import os
import unittest
from unittest.mock import patch

with patch.dict(os.environ, {
    "TELEGRAM_BOT_TOKEN": "MOCK_TOKEN",
    "TELEGRAM_CHAT_ID": "MOCK_CHAT",
}):
    handler = importlib.import_module("lambda_function")


class LambdaClassificationTest(unittest.TestCase):
    def check(self, voltage, expected_status, expected_alert):
        event = {"device": "TEST", "pressure_voltage": voltage, "pressure_adc": 1}
        with patch.object(handler, "send_telegram_message", return_value={"ok": True}) as send:
            result = handler.lambda_handler(event, None)
        self.assertEqual(result["status"], expected_status)
        self.assertEqual(result["accident_detected"], expected_alert)
        self.assertEqual(result["threshold"], 2.5)
        self.assertEqual(result["pressure_voltage"], voltage)
        self.assertEqual(send.call_count, int(expected_alert))

    def test_normal(self):
        self.check(2.35, "NORMAL", False)

    def test_boundary(self):
        self.check(2.5, "HIGH_PRESSURE", True)

    def test_high(self):
        self.check(3.30, "HIGH_PRESSURE", True)


if __name__ == "__main__":
    unittest.main()
