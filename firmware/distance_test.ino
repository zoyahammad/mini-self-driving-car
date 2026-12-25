// Distance test: HC-SR04 on ESP32
// Prints the distance in cm to the Serial Monitor (115200 baud), 5 times per second.
//
// Wiring:
//   HC-SR04 VCC  -> 5 V rail
//   HC-SR04 GND  -> GND rail
//   HC-SR04 TRIG -> ESP32 D13 (direct)
//   HC-SR04 ECHO -> 1 kOhm -> ESP32 D34, and D34 -> 2.2 kOhm -> GND
//   (the two resistors turn the sensor's 5 V echo into ~3.3 V for the ESP32)
//   Both pins are on the VIN side of the ESP32 (the row with free holes).

const int TRIG = 13;
const int ECHO = 34;  // D34 is input-only, which is perfect for reading the echo

// Returns distance in cm, or -1 if nothing was detected (out of range).
float readDistanceCm() {
  // Send a 10 microsecond pulse to start a measurement
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  // Measure how long the echo pin stays HIGH (time for sound to go and come back).
  // Timeout 25 ms ~ about 4 m, so we never wait forever.
  unsigned long duration = pulseIn(ECHO, HIGH, 25000);
  if (duration == 0) return -1;

  // Sound travels ~0.0343 cm per microsecond; divide by 2 because it goes there and back.
  return duration * 0.0343 / 2.0;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);
  Serial.println("Distance test starting...");
}

void loop() {
  float cm = readDistanceCm();
  if (cm < 0) {
    Serial.println("nothing in range");
  } else {
    Serial.print(cm, 1);
    Serial.println(" cm");
  }
  delay(200);
}
