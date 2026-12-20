#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <HTTPClient.h>

// =================================
// WIFI CONFIGURATION
// =================================

// WIFI CONFIGURATION
const char* WIFI_SSID     = "istam istam antunavu q";
const char* WIFI_PASSWORD = "123456789";
const char* SERVER_URL    = "http://10.176.205.7:5000/api/location";
const char* DEVICE_ID = "TRUCK-01";

// =================================
// OLED CONFIGURATION
// =================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// =================================
// GPS NEO-7M CONFIGURATION
// =================================

#define GPS_RX 16
#define GPS_TX 17

HardwareSerial gpsSerial(2);
TinyGPSPlus gps;

// =================================
// TIMING VARIABLES
// =================================

unsigned long lastOledUpdate = 0;
unsigned long lastServerPush = 0;
unsigned long lastWifiRetry = 0;

bool wifiConnected = false;

// =================================
// WIFI CONNECTION
// =================================

void connectWiFi() {

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    return;
  }

  Serial.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 15000) {

    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {

    wifiConnected = true;

    Serial.println("WiFi Connected!");

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

  } else {

    wifiConnected = false;

    Serial.println("WiFi Connection Failed");
  }
}

// =================================
// SEND GPS DATA TO SERVER
// =================================

void pushToServer(
  double lat,
  double lng,
  double speed,
  int sats
) {

  if (!wifiConnected ||
      WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (millis() - lastServerPush < 5000) {
    return;
  }

  lastServerPush = millis();

  HTTPClient http;

  http.begin(SERVER_URL);

  http.addHeader(
    "Content-Type",
    "application/json"
  );

  String body = "{";

  body += "\"device_id\":\"" +
          String(DEVICE_ID) + "\",";

  body += "\"lat\":" + String(lat, 6) + ",";

  body += "\"lng\":" + String(lng, 6) + ",";

  body += "\"speed\":" + String(speed, 1) + ",";

  body += "\"sats\":" + String(sats);

  body += "}";

  int code = http.POST(body);

  Serial.print("POST Response: ");
  Serial.println(code);

  if (code > 0) {
    Serial.println(http.getString());
  }

  http.end();
}

// =================================
// SETUP
// =================================

void setup() {

  Serial.begin(115200);

  delay(200);

  // GPS UART

  gpsSerial.begin(
    9600,
    SERIAL_8N1,
    GPS_RX,
    GPS_TX
  );

  // OLED I2C

  Wire.begin(21, 22);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS)) {

    Serial.println("OLED NOT FOUND");

    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);

  display.setCursor(20, 20);
  display.println("GPS TRACKING");

  display.setCursor(25, 35);
  display.println("INITIALIZING");

  display.display();

  delay(1500);

  // WIFI CONNECTION

  connectWiFi();

  Serial.println("GPS TRACKING SYSTEM STARTED");
}

// =================================
// MAIN LOOP
// =================================

void loop() {

  // READ GPS DATA CONTINUOUSLY

  while (gpsSerial.available()) {

    gps.encode(gpsSerial.read());
  }

  // WIFI RECONNECTION

  if (WiFi.status() != WL_CONNECTED) {

    wifiConnected = false;

    if (millis() - lastWifiRetry >= 10000) {

      lastWifiRetry = millis();

      connectWiFi();
    }

  } else {

    wifiConnected = true;
  }

  // OLED UPDATE EVERY 500ms

  if (millis() - lastOledUpdate >= 500) {

    lastOledUpdate = millis();

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);

    display.println("GPS TRACKING SYSTEM");

    display.println("--------------------");

    bool fix =
      gps.location.isValid() &&
      gps.location.age() < 5000;

    if (fix) {

      // GPS FIXED

      display.println("GPS: FIXED");

      display.print("SAT: ");

      display.println(
        gps.satellites.isValid()
        ? gps.satellites.value()
        : 0
      );

      display.print("LAT: ");

      display.println(
        gps.location.lat(),
        6
      );

      display.print("LON: ");

      display.println(
        gps.location.lng(),
        6
      );

      display.print("SPD: ");

      display.print(
        gps.speed.isValid()
        ? gps.speed.kmph()
        : 0.0,
        1
      );

      display.println(" km/h");

      display.print("WiFi: ");

      display.println(
        wifiConnected ? "CONNECTED" : "OFF"
      );

      // SEND DATA TO SERVER

      pushToServer(
        gps.location.lat(),
        gps.location.lng(),
        gps.speed.isValid()
        ? gps.speed.kmph()
        : 0.0,
        gps.satellites.isValid()
        ? gps.satellites.value()
        : 0
      );

      // SERIAL MONITOR

      Serial.println("--------------------");

      Serial.println("GPS FIXED");

      Serial.print("Latitude: ");
      Serial.println(gps.location.lat(), 6);

      Serial.print("Longitude: ");
      Serial.println(gps.location.lng(), 6);

      Serial.print("Speed: ");
      Serial.print(gps.speed.kmph());
      Serial.println(" km/h");

      Serial.print("Satellites: ");
      Serial.println(gps.satellites.value());

      Serial.print("WiFi: ");
      Serial.println(
        wifiConnected ? "CONNECTED" : "OFF"
      );

    } else {

      // GPS SEARCHING

      display.println("GPS: SEARCHING...");

      display.println();

      display.print("SAT: ");

      display.println(
        gps.satellites.isValid()
        ? gps.satellites.value()
        : 0
      );

      display.println();

      display.print("WiFi: ");

      display.println(
        wifiConnected ? "CONNECTED" : "OFF"
      );

      display.println("WAITING FOR GPS");

      Serial.println("--------------------");
      Serial.println("GPS SEARCHING...");
    }

    display.display();
  }
}