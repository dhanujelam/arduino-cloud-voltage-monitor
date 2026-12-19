// Credentials removed for public repo; see README / *.example.h

#if __has_include(<http_parser.h>)
#include <http_parser.h>
#endif
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "thingProperties.h"  // Arduino IoT Cloud properties
#include <WebServer.h>

#if defined(ESP32)
#if __has_include(<esp32-hal-ledc.h>)
#include <esp32-hal-ledc.h>
#define USE_ESP32_LEDC 1
#endif
#endif

// =========================
// Pin Configuration (ESP32)
// =========================
static const int PIN_ADC_VSENSE = 34;
static const int PIN_LED_RED = 17;
static const int PIN_LED_GREEN = 16;
static const int PIN_BUZZER = 18;

// ======================
// OLED Configuration
// ======================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ======================
// Measurement Settings
// ======================
static const float ADC_REF_V = 3.30f;
static const int ADC_MAX = 4095;
static const float VOLTAGE_MULTIPLIER = 5.747f;

static const int SMOOTH_WINDOW = 10;
float voltageSamples[SMOOTH_WINDOW];
int sampleIndex = 0;
int samplesFilled = 0;

// ======================
// Thresholds
// ======================
static const float LOW_THRESHOLD = 4.0f;

// ======================
// Buzzer Config
// ======================
struct BeepPattern {
  uint16_t onMs;
  uint16_t offMs;
};

static const BeepPattern BEEP_SLOW = {400, 1200};
static const BeepPattern BEEP_FAST = {180, 420};

static const int BUZZER_LEDC_CHANNEL = 0;
static const int BUZZER_LEDC_FREQ = 2500;
static const int BUZZER_LEDC_RES = 10;

// ======================
// State Machine
// ======================
enum VoltageState { STATE_LOW = 0, STATE_NORMAL = 1 };
VoltageState currentState = STATE_NORMAL;

// ======================
// IoT Cloud Timer
// ======================
unsigned long lastCloudUpdate = 0;
const unsigned long CLOUD_UPDATE_INTERVAL = 1000;

// ======================
// Web Server
// ======================
WebServer server(80);
float currentVoltage = 0.0;

String webPage(float v, bool buzzerState, bool redLED, bool greenLED) {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'><meta http-equiv='refresh' content='2'>";
  html += "<style>body{font-family:Arial;text-align:center;background:#101820;color:#FEE715;margin:0;padding:20px;}";
  html += "h1{color:#FEE715;font-size:2em;margin-bottom:30px;}";
  html += ".ok{color:#0f0;} .low{color:#f00;}";
  html += ".box{border:2px solid #FEE715;padding:20px;margin:20px auto;border-radius:15px;max-width:400px;background:#1a1a2e;}";
  html += ".voltage{font-size:3em;font-weight:bold;margin:20px 0;}";
  html += ".status{font-size:1.5em;margin:15px 0;padding:10px;border-radius:8px;background:#2a2a3e;}";
  html += ".indicator{display:inline-block;width:15px;height:15px;border-radius:50%;margin-right:10px;}";
  html += ".cloud-badge{padding:5px 10px;border-radius:5px;background:#0f0;color:#000;font-weight:bold;display:inline-block;margin:10px;}</style>";
  html += "</head><body><h1>ðï¸ Moto Track Monitor</h1>";
  
  if (ArduinoCloud.connected()) {
    html += "<div class='cloud-badge'>âï¸ CLOUD CONNECTED</div>";
  }
  
  html += "<div class='box'>";
  html += "<div class='voltage " + String(v < LOW_THRESHOLD ? "low" : "ok") + "'>" + String(v, 2) + " V</div>";
  
  if (v < LOW_THRESHOLD)
    html += "<div class='status low'><strong>â ï¸ State: LOW VOLTAGE</strong></div>";
  else
    html += "<div class='status ok'><strong>â State: NORMAL</strong></div>";
  
  html += "<hr style='border-color:#FEE715;margin:20px 0;'>";
  html += "<div style='text-align:left;padding:10px;'>";
  html += "<p><span class='indicator' style='background:" + String(redLED ? "#f00" : "#333") + ";'></span>Red LED: <strong>" + String(redLED ? "ON" : "OFF") + "</strong></p>";
  html += "<p><span class='indicator' style='background:" + String(greenLED ? "#0f0" : "#333") + ";'></span>Green LED: <strong>" + String(greenLED ? "ON" : "OFF") + "</strong></p>";
  html += "<p><span class='indicator' style='background:" + String(buzzerState ? "#ff0" : "#333") + ";'></span>Buzzer: <strong>" + String(buzzerState ? "ON" : "OFF") + "</strong></p>";
  html += "</div>";
  html += "<p style='margin-top:20px;opacity:0.6;'><small>Local IP: " + WiFi.localIP().toString() + "</small></p>";
  html += "<p style='opacity:0.6;'><small>Network: " + String(WiFi.SSID()) + "</small></p>";
  html += "</div></body></html>";
  return html;
}

// ======================
// Function Declarations
// ======================
float readVoltage();
float addAndGetSmoothedVoltage(float v);
void updateState(float v);
void applyOutputs();
void updateCloudVariables(float v);
void drawDisplay(float v);
void onBuzzerEnableChange();

// ======================
// Helper Functions
// ======================
inline void buzzerStart() {
#ifdef USE_ESP32_LEDC
  ledcWriteTone(BUZZER_LEDC_CHANNEL, BUZZER_LEDC_FREQ);
  ledcWrite(BUZZER_LEDC_CHANNEL, (1 << BUZZER_LEDC_RES) - 1);
#else
  tone(PIN_BUZZER, BUZZER_LEDC_FREQ);
#endif
}

inline void buzzerStop() {
#ifdef USE_ESP32_LEDC
  ledcWrite(BUZZER_LEDC_CHANNEL, 0);
#else
  noTone(PIN_BUZZER);
#endif
}

float readVoltage() {
  int raw = analogRead(PIN_ADC_VSENSE);
  float v_adc = (raw * ADC_REF_V) / (float)ADC_MAX;
  float v_source = v_adc * VOLTAGE_MULTIPLIER;
  return addAndGetSmoothedVoltage(v_source);
}

float addAndGetSmoothedVoltage(float v) {
  voltageSamples[sampleIndex] = v;
  sampleIndex = (sampleIndex + 1) % SMOOTH_WINDOW;
  if (samplesFilled < SMOOTH_WINDOW) samplesFilled++;
  float sum = 0.0f;
  for (int i = 0; i < samplesFilled; ++i) sum += voltageSamples[i];
  return sum / (float)samplesFilled;
}

void updateState(float v) {
  currentState = (v < LOW_THRESHOLD) ? STATE_LOW : STATE_NORMAL;
}

void applyOutputs() {
  if (currentState == STATE_LOW) {
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_GREEN, LOW);
    buzzerStart();
  } else {
    digitalWrite(PIN_LED_RED, LOW);
    digitalWrite(PIN_LED_GREEN, HIGH);
    buzzerStop();
  }
}

void updateCloudVariables(float v) {
  voltage = v;
  if (currentState == STATE_LOW) {
    systemState = "LOW (cutoff)";
    isAlarmActive = true;
  } else {
    systemState = "NORMAL";
    isAlarmActive = false;
  }
  ledRedStatus = (currentState == STATE_LOW);
  ledGreenStatus = (currentState == STATE_NORMAL);
}

void drawDisplay(float v) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("IP:");
  display.println(WiFi.localIP());
  if (ArduinoCloud.connected()) display.print("[CLOUD]");
  
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.print(v, 2);
  display.print("V");
  
  display.setTextSize(1);
  display.setCursor(0, 26);
  if (currentState == STATE_LOW)
    display.print("State: LOW");
  else
    display.print("State: NORMAL");
  display.display();
}

void onBuzzerEnableChange() {
  Serial.print("Buzzer Enable changed to: ");
  Serial.println(buzzerEnable ? "ON" : "OFF");
  if (!buzzerEnable) buzzerStop();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n\n=================================");
  Serial.println("   Moto Track Starting...");
  Serial.println("=================================\n");

  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_ADC_VSENSE, INPUT);
  analogSetAttenuation(ADC_11db);

#ifdef USE_ESP32_LEDC
  ledcAttachPin(PIN_BUZZER, BUZZER_LEDC_CHANNEL);
  ledcSetup(BUZZER_LEDC_CHANNEL, BUZZER_LEDC_FREQ, BUZZER_LEDC_RES);
#else
  pinMode(PIN_BUZZER, OUTPUT);
#endif
  buzzerStop();

  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("â ï¸  No OLED found!");
  } else {
    Serial.println("â OLED initialized");
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println("Connecting...");
    display.display();
  }

  // Initialize Arduino IoT Cloud
  Serial.println("--- Connecting to Arduino Cloud ---");
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();

  // Wait for WiFi connection from IoT Cloud
  Serial.println("\nWaiting for WiFi connection...");
  int timeout = 0;
  while (WiFi.status() != WL_CONNECTED && timeout < 30) {
    delay(500);
    Serial.print(".");
    timeout++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nâ WiFi Connected!\n");
    Serial.println("=================================");
    Serial.println("   CONNECTION INFO");
    Serial.println("=================================");
    Serial.print("Network: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.println("\nð Open browser and visit:");
    Serial.print("   http://");
    Serial.println(WiFi.localIP());
    Serial.println("=================================\n");
  } else {
    Serial.println("\nâ WiFi Connection Failed!");
  }

  // ========== Web Server ==========
  Serial.println("--- Starting Web Server ---");
  
  server.on("/", []() {
    bool redState = digitalRead(PIN_LED_RED);
    bool greenState = digitalRead(PIN_LED_GREEN);
    bool buzzerState = (currentState == STATE_LOW);
    server.send(200, "text/html", webPage(currentVoltage, buzzerState, redState, greenState));
    Serial.print("ð Page served to: ");
    Serial.println(server.client().remoteIP());
  });
  
  server.onNotFound([]() {
    server.send(404, "text/plain", "404: Not Found");
  });
  
  server.begin();
  Serial.println("â Web server started!\n");

  float v0 = (analogRead(PIN_ADC_VSENSE) * ADC_REF_V) / (float)ADC_MAX;
  for (int i = 0; i < SMOOTH_WINDOW; ++i) voltageSamples[i] = v0;
  samplesFilled = SMOOTH_WINDOW;
  
  Serial.println("=================================");
  Serial.println("   System Ready!");
  Serial.println("=================================\n");
}

void loop() {
  ArduinoCloud.update();
  
  currentVoltage = readVoltage();
  updateState(currentVoltage);
  applyOutputs();
  drawDisplay(currentVoltage);

  unsigned long now = millis();
  if (now - lastCloudUpdate >= CLOUD_UPDATE_INTERVAL) {
    updateCloudVariables(currentVoltage);
    lastCloudUpdate = now;
  }

  server.handleClient();
  delay(50);
}
