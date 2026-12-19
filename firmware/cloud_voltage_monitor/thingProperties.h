
#pragma once
#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>

// --- Device Credentials ---
const char DEVICE_LOGIN_NAME[] = "YOUR_ARDUINO_CLOUD_DEVICE_ID";
const char DEVICE_KEY[]        = "YOUR_ARDUINO_CLOUD_SECRET_KEY";

// --- WiFi Credentials ---
const char SSID[]     = "YOUR_WIFI_SSID";
const char PASS[]     = "YOUR_WIFI_PASSWORD";

// --- Cloud Variables ---
float voltage;
String systemState;
bool isAlarmActive;
bool ledRedStatus;
bool ledGreenStatus;
bool buzzerEnable = true;

// --- Function Declaration ---
void onBuzzerEnableChange();

// --- Properties Initialization ---
void initProperties() {
  ArduinoCloud.setBoardId(DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(DEVICE_KEY);
  
  ArduinoCloud.addProperty(voltage, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(systemState, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(isAlarmActive, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(ledRedStatus, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(ledGreenStatus, READ, ON_CHANGE, NULL);
  ArduinoCloud.addProperty(buzzerEnable, READWRITE, ON_CHANGE, onBuzzerEnableChange);
}
