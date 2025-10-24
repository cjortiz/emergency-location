#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include <HTTPClient.h>

TinyGPSPlus gps;
HardwareSerial gpsSerial(2); // GPS: RX=16, TX=17

bool smsSent = false;

const char *ssid = "PLDTHOMEFIBR37e90";
const char *password = "PLDTWIFIy5kqh";

// 👇 Function must be above setup() or forward-declared
// void sendSMS(double lat, double lng)
// {
//   String message = "GPS Location:\nLat: " + String(lat, 6) + "\nLng: " + String(lng, 6);
//   Serial.println("Sending SMS...");
//   Serial.println(message);

//   sim800.println("AT+CMGF=1"); // Text mode
//   delay(1000);
//   sim800.println("AT+CMGS=\"+639762912232\""); // Replace with your number
//   delay(1000);
//   sim800.print(message);
//   delay(500);
//   sim800.write(26); // Ctrl+Z
//   Serial.println("SMS command sent.");
// }

void setup()
{
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17); // GPS: RX=16, TX=17

  Serial.println("System starting...");
  delay(2000);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Connected to WiFi");

}

void sendSMS(String phone, String message)
{
  if (WiFi.status() == WL_CONNECTED)
  {
    HTTPClient http;
    http.begin("https://textbelt-sms.p.rapidapi.com/text");

    // Add RapidAPI headers
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    http.addHeader("x-rapidapi-key", "d879ee695cmsh2a480039ebe6d7bp15ce5ejsn02e48930f3f0");
    http.addHeader("x-rapidapi-host", "textbelt-sms.p.rapidapi.com");

    String postData = "phone=" + phone + "&message=" + message ;
    int httpResponseCode = http.POST(postData);

    if (httpResponseCode > 0)
    {
      String response = http.getString();
      Serial.println("Response: " + response);
    }
    else
    {
      Serial.println("Error sending SMS: " + String(httpResponseCode));
    }

    http.end();
  }
}

bool getGPSFix(double &latitude, double &longitude)
{
  while (true)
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
      return true; // GPS fix obtained, exit function
    }

    // Optional: print status while waiting
    Serial.println("Waiting for GPS fix...");
    delay(1000);
  }
}

void loop()
{

  double lat, lng;
  if (!smsSent && getGPSFix(lat, lng))
  {
    Serial.print("Latitude: ");
    Serial.println(lat, 6);
    Serial.print("Longitude: ");
    Serial.println(lng, 6);

    String message = "Latitude: " + String(lat, 6) + ", Longitude: " + String(lng, 6);
    sendSMS("+639762912232", message);
    smsSent = true; // ensures SMS is sent only once
  }
}
