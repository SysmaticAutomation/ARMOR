#include <SoftwareSerial.h>
#include <TinyGPS++.h>
#include <DHT.h>

// ====================== DHT11 SENSOR ======================
#define DHTPIN A0
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ====================== PULSE SENSOR ======================
const int pulsePin = A1;
int pulseValue = 0;

// ====================== GSM MODULE ======================
SoftwareSerial sim900(10, 11);   // SIM900A (TX=11, RX=10)

// ====================== GPS MODULE ======================
TinyGPSPlus gps;
SoftwareSerial gpsSerial(4, 3);  // GPS (TX -> D4), (RX -> D3)

// ====================== BUTTON ==========================
const int buttonPin = 7;

// ====================== ALERT LOGIC ======================
bool smsSent = false;   // Prevents repeated SMS until condition resets

void setup() {
  Serial.begin(9600);

  // Start GSM
  sim900.begin(9600);
  Serial.println("ARMOR");

  // Start GPS
  gpsSerial.begin(9600);

  // Start DHT11
  dht.begin();

  pinMode(buttonPin, INPUT_PULLUP);  // Button active LOW

  delay(2000);

  // GSM CONFIG
  sim900.println("AT");            delay(1000);
  sim900.println("AT+CMGF=1");     delay(1000);
  sim900.println("AT+CNMI=1,2,0,0,0"); delay(1000);
}

void loop() {

  // ------------------------ GPS READ ------------------------
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // ------------------------ SENSOR READINGS ------------------------
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  pulseValue = analogRead(pulsePin);
  int pulseRate = map(pulseValue, 0, 1023, 40, 150);

  int buttonPressed = (digitalRead(buttonPin) == LOW);  // TRUE when pressed
  bool tempHigh = (temperature > 35);
  bool pulseHigh = (pulseRate > 70);

  // ------------------------ DISPLAY ------------------------
  Serial.println("----------- LIVE DATA -----------");
  Serial.print("Temp: "); Serial.println(temperature);
  Serial.print("Humidity: "); Serial.println(humidity);
  Serial.print("Pulse RAW: "); Serial.println(pulseValue);
  Serial.print("Pulse Rate: "); Serial.println(pulseRate);

  if (gps.location.isValid()) {
    Serial.print("GPS: ");
    Serial.print(gps.location.lat(), 6);
    Serial.print(", ");
    Serial.println(gps.location.lng(), 6);
  } else {
    Serial.println("GPS: Not Fixed");
  }
  Serial.println("--------------------------------");
  delay(500);

  // ------------------------ CONDITION CHECK ------------------------
  if ((buttonPressed || tempHigh || pulseHigh) && !smsSent) {
    Serial.println("ALERT! Condition TRUE. Sending SMS...");

    sendEmergencySMS(temperature, pulseRate);
    smsSent = true;   // Block further sending
  }

  // ------------------------ RESET CONDITION ------------------------
  if (!buttonPressed && !tempHigh && !pulseHigh) {
    smsSent = false;  // All conditions normal → allow next SMS
  }

  // Print GSM response
  if (sim900.available()) {
    Serial.write(sim900.read());
  }
}

// ====================================================================
//                       SEND EMERGENCY SMS
// ====================================================================

void sendEmergencySMS(float temp, int pulse) {
  String message = "EMERGENCY ALERT!\n";

  message += "Temperature: " + String(temp) + " C\n";
  message += "Pulse: " + String(pulse) + " BPM\n";

  // If GPS is valid, attach location
  if (gps.location.isValid()) {
    float latitude = gps.location.lat();
    float longitude = gps.location.lng();

    String mapLink = "https://www.google.com/maps/?q=" 
                      + String(latitude, 6) + "," 
                      + String(longitude, 6);

    message += "Location:\nLat: " + String(latitude, 6);
    message += "\nLon: " + String(longitude, 6);
    message += "\nGoogle Maps: " + mapLink;
  } 
  else {
    message += "GPS NOT FIXED!";
  }

  sendSMS("1111111111", message);//your number
}

// ====================================================================
//                       SEND NORMAL SMS FUNCTION
// ====================================================================

void sendSMS(String number, String message) {
  Serial.println("Sending SMS...");

  sim900.print("AT+CMGS=\"");
  sim900.print(number);
  sim900.println("\"");
  delay(1500);

  sim900.print(message);
  delay(1500);

  sim900.write(26); // CTRL+Z
  delay(3000);

  Serial.println("SMS Sent!");
}