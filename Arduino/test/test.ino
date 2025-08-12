#include "DHT.h"
#include <FirebaseESP8266.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ESP8266WiFi.h>
#include <time.h>

//WIFI credentials
#define WIFI_SSID ""
#define WIFI_PASSWORD ""

//Firebase details
#define FIREBASE_HOST ""
#define FIREBASE_AUTH ""

//DHT22 sensor pin
#define DHTPIN D2
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

//moisture sensor pin
#define MOISTURE_PIN A0

//Waterproof sensor
#define ONE_WIRE_BUS D5
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature ds18b20(&oneWire);

//Firebase
FirebaseData firebaseData;
FirebaseAuth auth;
FirebaseConfig config;


void setup(){
  Serial.begin(115200);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wifi");
  while (WiFi.status() != WL_CONNECTED){
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n Connected to WIFI");

  //firebase config
  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);

  dht.begin();//start the dht22
  ds18b20.begin();

  //timestamp
  configTime(19800, 0, "pool.ntp.org", "time.nist.gov");
  waitForTime();
}

void loop(){

 //for dht22 sensor
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
// for the moisture sensor
  int moistureRaw = analogRead(MOISTURE_PIN);
  float moisturePercent = map(moistureRaw, 703, 503, 0, 100);
//waterproof sensor
  ds18b20.requestTemperatures();
  float soilTemp = ds18b20.getTempCByIndex(0);

  if(isnan(humidity) || isnan(temperature) || soilTemp == -127.00){
    Serial.println("Failed to read from the DHT sensor");
    return;
  }

  //time for history
  time_t now = time(nullptr);
  struct tm *timeinfo = localtime(&now);

  char timeBuffer[20];
  strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", timeinfo);
  String timestamp = String(timeBuffer);

  timestamp.replace(" ", "_");
  timestamp.replace(":", "-");

  Serial.println("Time: " + timestamp);

  Serial.println("Sending data to firebase..");
  //real time data
  if(Firebase.setFloat(firebaseData, "/soilMonitor/temperature", temperature)) {
    Serial.println("Temperature sent successfully");
  }else{
    Serial.println(firebaseData.errorReason());
  }

  if(Firebase.setFloat(firebaseData, "/soilMonitor/humidity", humidity)) {
    Serial.println("Humidity sent successfully");
  }else{
    Serial.println(firebaseData.errorReason());
  }

  if(Firebase.setFloat(firebaseData, "/soilMonitor/moisture", moisturePercent)) {
    Serial.println("Moisture sent successfully");
  }else{
    Serial.println(firebaseData.errorReason());
  }

  if(Firebase.setFloat(firebaseData, "/soilMonitor/soilTemperature", soilTemp)){
    Serial.println("SoilTemp is sent successfully");
  }else{
    Serial.println(firebaseData.errorReason());
  }

  //for historical Data
  String historyPath = "/history/" + timestamp;
  Firebase.setFloat(firebaseData, historyPath + "/temperature", temperature);
  Firebase.setFloat(firebaseData, historyPath + "/humidity", humidity);
  Firebase.setFloat(firebaseData, historyPath + "/moisture", moisturePercent);
  Firebase.setFloat(firebaseData, historyPath + "/soilTemperature", soilTemp);

  delay(5000);
}
void waitForTime(){
  Serial.print("Waiting for time");
  while(time(nullptr)<100000){
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nTime is corrected");
}