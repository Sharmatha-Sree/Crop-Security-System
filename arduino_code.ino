#include <SoftwareSerial.h>

// Pin definitions
#define PIR_PIN 2
#define TRIG_PIN 3
#define ECHO_PIN 4
#define RELAY_PIN 8
#define GSM_RX 5   // Arduino RX (to GSM TX)
#define GSM_TX 7   // Arduino TX (to GSM RX via divider)
#define RAIN_DO 6
#define RAIN_AO A0

// GSM module on SoftwareSerial
SoftwareSerial gsm(GSM_RX, GSM_TX);  // RX, TX

// Variables
long duration;
int distance;
bool intruderDetected = false;

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(RAIN_DO, INPUT);

  digitalWrite(RELAY_PIN, HIGH);  // Relay OFF initially (active LOW)

  Serial.begin(9600);  
  gsm.begin(9600);     

  delay(2000);
  Serial.println("System Initialized...");
}

void loop() {
  intruderDetected = false;

  // Step 1: PIR detection
  if (digitalRead(PIR_PIN) == HIGH) {
    Serial.println("PIR detected movement!");
    delay(100);  // small debounce

    // Step 2: Ultrasonic confirmation
    distance = getDistance();
    Serial.print("Distance: ");
    Serial.println(distance);

    if (distance > 0 && distance < 100) { 
      intruderDetected = true;
    }
  }

  // Step 3: Relay + LED control
  if (intruderDetected) {
    digitalWrite(RELAY_PIN, LOW);  // Relay ON (active LOW) → LED ON
    Serial.println("Intruder detected → Relay ON, LED ON");
    sendSMS("Alert! Intruder detected in your field.");
    delay(3000); // avoid multiple SMS flooding
  } else {
    digitalWrite(RELAY_PIN, HIGH); // Relay OFF → LED OFF
  }

  // Step 4: Rain detection
  int rainDigital = digitalRead(RAIN_DO);
  int rainAnalog = analogRead(RAIN_AO);

  if (rainDigital == LOW || rainAnalog < 500) {
    Serial.println("Rain detected!");
    sendSMS("Rain detected in your field!");
    delay(3000);
  }

  delay(200); // small loop delay
}

// Function to measure distance
int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 20000UL); 
  if (duration == 0) return -1;
  distance = duration * 0.034 / 2;
  return distance;
}

// Function to send SMS
void sendSMS(String message) {
  gsm.println("AT+CMGF=1");   // Set SMS mode
  delay(300);
  gsm.println("AT+CMGS=\"+916380751193\"");  // ✅ Your number here
  delay(300);
  gsm.print(message);
  delay(300);
  gsm.write(26);  // Ctrl+Z to send
  delay(1500);
}