#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>

#include "secrets.h"

// =====================================================
// I2C pins for ADS1115
// Keep these the same as your working ADS1115 test.
// =====================================================
#define SDA_PIN 13
#define SCL_PIN 14

// =====================================================
// Existing AWS MQTT topic
// Keep this for now so the existing IoT Rule continues
// to receive the messages.
// =====================================================
#define AWS_IOT_PUBLISH_TOPIC "esp32/ldr"

// =====================================================
// Pressure threshold
// Based on your calibration tests.
// >= 2.5 V = HIGH PRESSURE
// <  2.5 V = NORMAL
// =====================================================
#define PRESSURE_THRESHOLD 2.5

// =====================================================
// AWS / MQTT objects
// =====================================================
WiFiClientSecure net;
PubSubClient client(net);

// ADS1115
Adafruit_ADS1115 ads;


// =====================================================
// Connect ESP32-CAM to Wi-Fi
// =====================================================
void connectWiFi()
{
  Serial.println();
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected!");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}


// =====================================================
// Connect ESP32-CAM to AWS IoT Core
// =====================================================
void connectAWS()
{
  Serial.println();
  Serial.println("Connecting to AWS IoT Core...");

  while (!client.connected())
  {
    Serial.print("Attempting MQTT connection...");

    // Keep the existing Thing name as MQTT Client ID.
    if (client.connect("ESP32CAM_LDR"))
    {
      Serial.println("connected!");
    }
    else
    {
      Serial.print("failed, MQTT state = ");
      Serial.println(client.state());

      delay(5000);
    }
  }
}


// =====================================================
// Read pressure sensor and publish to AWS
// =====================================================
void readPressureAndPublish()
{
  long totalADC = 0;

  // Take 10 readings to reduce noise
  for (int i = 0; i < 10; i++)
  {
    totalADC += ads.readADC_SingleEnded(0);
    delay(20);
  }

  int16_t adcValue = totalADC / 10;

  // Convert ADC reading to voltage
  float voltage = ads.computeVolts(adcValue);

  // ===================================================
  // Determine pressure status
  // ===================================================
  const char* status;

  if (voltage >= PRESSURE_THRESHOLD)
  {
    status = "HIGH_PRESSURE";
  }
  else
  {
    status = "NORMAL";
  }

  // ===================================================
  // Serial Monitor
  // ===================================================
  Serial.println();
  Serial.println("====================================");
  Serial.println("ACCIDENT SENSOR READING");
  Serial.println("====================================");

  Serial.print("ADC Value: ");
  Serial.println(adcValue);

  Serial.print("Pressure Voltage: ");
  Serial.print(voltage, 4);
  Serial.println(" V");

  Serial.print("Threshold: ");
  Serial.print(PRESSURE_THRESHOLD, 2);
  Serial.println(" V");

  Serial.print("Status: ");
  Serial.println(status);

  // ===================================================
  // Create JSON payload
  // ===================================================
  StaticJsonDocument<256> doc;

  doc["device"] = "ESP32CAM_ACCIDENT";
  doc["pressure_adc"] = adcValue;
  doc["pressure_voltage"] = voltage;
  doc["threshold"] = PRESSURE_THRESHOLD;
  doc["status"] = status;

  char payload[256];

  serializeJson(doc, payload);

  // ===================================================
  // Publish to AWS IoT
  // ===================================================
  Serial.print("Publishing: ");
  Serial.println(payload);

  if (client.publish(AWS_IOT_PUBLISH_TOPIC, payload))
  {
    Serial.println("Message published successfully!");
  }
  else
  {
    Serial.println("Message publish failed!");
  }
}


// =====================================================
// Setup
// =====================================================
void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("====================================");
  Serial.println("ESP32-CAM ACCIDENT SENSOR SYSTEM");
  Serial.println("====================================");

  // ===================================================
  // Start I2C
  // ===================================================
  Wire.begin(SDA_PIN, SCL_PIN);

  Serial.println("Starting ADS1115...");

  if (!ads.begin(0x48, &Wire))
  {
    Serial.println("ERROR: ADS1115 NOT FOUND!");

    while (1)
    {
      delay(1000);
    }
  }

  Serial.println("ADS1115 detected!");

  // ADS1115 gain:
  // ±4.096 V measurement range
  ads.setGain(GAIN_ONE);

  // ===================================================
  // Connect to Wi-Fi
  // ===================================================
  connectWiFi();

  // ===================================================
  // Configure TLS certificates
  // ===================================================
  net.setCACert(AWS_ROOT_CA);
  net.setCertificate(AWS_CERTIFICATE);
  net.setPrivateKey(AWS_PRIVATE_KEY);

  // ===================================================
  // Configure AWS IoT MQTT
  // ===================================================
  client.setServer(AWS_IOT_ENDPOINT, 8883);

  // ===================================================
  // Connect to AWS
  // ===================================================
  connectAWS();
}


// =====================================================
// Main loop
// =====================================================
void loop()
{
  // Reconnect if MQTT connection is lost
  if (!client.connected())
  {
    connectAWS();
  }

  client.loop();

  // Read sensor and publish
  readPressureAndPublish();

  // Publish every 5 seconds
  delay(5000);
}
