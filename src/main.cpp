#include <Arduino.h>
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#define THINGSBOARD_ENABLE_PROGMEM 0
#elif defined(ESP32) || defined(RASPBERRYPI_PICO) || defined(RASPBERRYPI_PICO_W)
#include <WiFi.h>
#endif

#include <Arduino_MQTT_Client.h>
#include <Server_Side_RPC.h>
#include <Attribute_Request.h>
#include <Shared_Attribute_Update.h>
#include <ThingsBoard.h>

constexpr char WIFI_SSID[] = "LOL";
constexpr char WIFI_PASSWORD[] = "12345678";

constexpr char TOKEN[] = "CQxfNrFeiWia3gz16vkh";
constexpr char THINGSBOARD_SERVER[] = "demo.thingsboard.io";
constexpr uint16_t THINGSBOARD_PORT = 1883U;
constexpr uint16_t MAX_MESSAGE_SEND_SIZE = 128U;
constexpr uint16_t MAX_MESSAGE_RECEIVE_SIZE = 128U;

// Initialize underlying client, used to establish a connection
WiFiClient wifiClient;

// Initalize the Mqtt client instance
Arduino_MQTT_Client mqttClient(wifiClient);
ThingsBoard tb(mqttClient, MAX_MESSAGE_SEND_SIZE);

#include <TinyGPS++.h> 
#define SOC_RX0 3
#define SOC_TX0 1
#define GPS_BAUD 9600
TinyGPSPlus gps;
HardwareSerial gpsSerial(0);
int GPS_IND = 12;
float speedKmph;
float data_long, data_lat, data_speed, data_alti;
int data_UTC_year, data_UTC_month, data_UTC_day, data_UTC_hours, data_UTC_minute, data_UTC_sec, data_HDOP, data_sat;
unsigned long gps_start, last_gps = 0;

void Data_GPS() {
  // This sketch displays information every time a new sentence is correctly encoded.
  unsigned long gps_start = millis();

  if (gps_start - last_gps >= 1000) {
     last_gps = gps_start;

    while (gpsSerial.available() > 0) {
      gps.encode(gpsSerial.read());
    }
    if (gps.location.isUpdated()) {
      speedKmph = gps.speed.kmph(); 
      data_long = (gps.location.lng());
      data_lat = (gps.location.lat());
      data_speed = gps.speed.kmph();
      data_alti = gps.altitude.meters();
      data_UTC_year = (gps.date.year());
      data_UTC_month = (gps.date.month());
      data_UTC_day = (gps.date.day());
      data_UTC_hours = (gps.time.hour()+7);
      data_UTC_minute = (gps.time.minute());
      data_UTC_sec = (gps.time.second());
      data_HDOP = (gps.hdop.value() / 100.0);
      data_sat = gps.satellites.value();

      digitalWrite(GPS_IND, HIGH);  
    tb.sendTelemetryData("lat", data_lat);
    tb.sendTelemetryData("long", data_long);
      Serial.print(" Latitude = ");     Serial.println(data_lat,8);
      Serial.print(" Longitude = ");    Serial.println(data_long,8);
      Serial.print(" Speed (km/h) = "); Serial.println(data_speed, 2);
      Serial.print(" Altitude = ");     Serial.println(data_alti, 2);
      Serial.print(" HDOP = ");         Serial.println(data_HDOP);
      Serial.print(" Satelit = ");      Serial.println(data_sat);

      }
      else{ 
      Serial.println("Failed to get Satelit!");
      digitalWrite(GPS_IND, LOW); 
    }
      
  }
}

void setup() {
  // put your setup code here, to run once:
 Serial.begin(115200);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println(" Terhubung!");
  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, SOC_RX0, SOC_TX0);

}


void loop() {
  // put your main code here, to run repeatedly:
  if (!tb.connected()) {
    char message[Helper::detectSize(THINGSBOARD_SERVER, TOKEN)];
    snprintf(message, sizeof(message), THINGSBOARD_SERVER, TOKEN);
    Serial.println(message);
    if (!tb.connect(THINGSBOARD_SERVER, TOKEN, THINGSBOARD_PORT)) {
      Serial.println("Failed to connect");
      return;
    }
  }

  tb.loop();
Data_GPS();

}
