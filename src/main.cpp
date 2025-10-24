#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <HTTPClient.h>

// === GPS Setup ===
TinyGPSPlus gps;
HardwareSerial gpsSerial(2); // RX=16, TX=17

// === WiFi Credentials ===
const char *ssid = "moto g22_3087";
const char *password = "mamamayet";

// === Semaphore API Credentials ===
const char *semaphoreApiUrl = "https://api.semaphore.co/api/v4/messages";
const char *apiKey = "66c026e295385f5b68213d656b7fc3d4"; // Replace with your real API key
const char *recipient = "09762912232";                     // Replace with your phone number

// === LED Pins ===
#define WIFI_LED 25
#define GPS_LED 26

// === State Flags ===
bool smsSent = false;
bool wifiConnected = false;

// === Function Prototypes ===
void connectWiFi();
void sendSMS(const String &phone, const String &message);
bool getGPSFix(double &latitude, double &longitude);

// === WiFi Connection Function ===
void connectWiFi()
{
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    digitalWrite(WIFI_LED, !digitalRead(WIFI_LED)); // Blink while connecting
    delay(500);
    Serial.print(".");
  }

  digitalWrite(WIFI_LED, HIGH); // ON when connected
  Serial.println("\n✅ Connected to WiFi!");
  wifiConnected = true;
}

// === Semaphore SMS Sender ===
void sendSMS(const String &phone, const String &message)
{
  if (WiFi.status() == WL_CONNECTED)
  {
    HTTPClient http;
    http.begin(semaphoreApiUrl);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    String postData = "apikey=" + String(apiKey) + "&number=" + phone + "&message=" + message;

    int httpResponseCode = http.POST(postData);

    if (httpResponseCode > 0)
    {
      String response = http.getString();
      Serial.println("📨 Semaphore Response: " + response);
    }
    else
    {
      Serial.println("❌ Error sending SMS. HTTP code: " + String(httpResponseCode));
    }

    http.end();
  }
  else
  {
    Serial.println("⚠️ WiFi not connected!");
    digitalWrite(WIFI_LED, LOW);
  }
}

// === GPS Fix Function ===
bool getGPSFix(double &latitude, double &longitude)
{
  unsigned long startTime = millis();
  bool hasFix = false;

  while (millis() - startTime < 60000) // Wait up to 60 seconds
  {
    while (gpsSerial.available())
    {
      char c = gpsSerial.read();
      gps.encode(c);
    }

    if (gps.location.isValid())
    {
      latitude = gps.location.lat();
      longitude = gps.location.lng();
      hasFix = true;
      break;
    }

    // Blink GPS LED while waiting
    digitalWrite(GPS_LED, !digitalRead(GPS_LED));
    Serial.println("Waiting for GPS fix...");
    delay(1000);
  }

  digitalWrite(GPS_LED, hasFix ? HIGH : LOW);
  return hasFix;
}

// === Setup ===
void setup()
{
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  pinMode(WIFI_LED, OUTPUT);
  pinMode(GPS_LED, OUTPUT);

  digitalWrite(WIFI_LED, LOW);
  digitalWrite(GPS_LED, LOW);

  Serial.println("System starting...");
  delay(2000);

  connectWiFi();

  // Optional: test SMS
  sendSMS(recipient, "🛰️ System online and ready.");
}

// === Loop ===
void loop()
{
  double lat, lng;

  if (!smsSent)
  {
    if (getGPSFix(lat, lng))
    {
      Serial.printf("✅ GPS Fix: Latitude: %.6f, Longitude: %.6f\n", lat, lng);

      String message = "📍 GPS Location:\nLatitude: " + String(lat, 6) +
                       "\nLongitude: " + String(lng, 6);

      sendSMS(recipient, message);
      smsSent = true;
    }
    else
    {
      Serial.println("❌ No GPS fix obtained. Retrying in 10 seconds...");
      delay(10000);
    }
  }
}
