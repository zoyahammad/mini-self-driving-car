// Motor test: ESP32 + TB6612FNG
// Spins each motor forward/backward at different speeds, then both together.
// Needs the "esp32 by Espressif" board package, version 3.x.

// ESP32 pins -> TB6612 pins
const int PWMA = 25;  // motor A speed
const int AIN1 = 26;  // motor A direction
const int AIN2 = 27;
const int PWMB = 14;  // motor B speed
const int BIN1 = 33;  // motor B direction
const int BIN2 = 32;

const int PWM_FREQ = 20000;  // 20 kHz: above hearing, so the motors don't whine
const int PWM_BITS = 8;      // speed values 0..255

// speed: -255 (full backward) .. 0 (stop) .. 255 (full forward)
void setMotor(int pwmPin, int in1, int in2, int speed) {
  if (speed > 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else if (speed < 0) {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
  }
  ledcWrite(pwmPin, abs(speed));
}

void motorA(int speed) { setMotor(PWMA, AIN1, AIN2, speed); }
void motorB(int speed) { setMotor(PWMB, BIN1, BIN2, speed); }

void step(const char *label, int a, int b, int ms) {
  Serial.println(label);
  motorA(a);
  motorB(b);
  delay(ms);
}

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  ledcAttach(PWMA, PWM_FREQ, PWM_BITS);
  ledcAttach(PWMB, PWM_FREQ, PWM_BITS);
  motorA(0);
  motorB(0);
  Serial.println("Motor test starting in 3 s...");
  delay(3000);
}

void loop() {
  step("A forward, half speed", 128, 0, 2000);
  step("A forward, full speed", 255, 0, 2000);
  step("A backward", -200, 0, 2000);
  step("stop", 0, 0, 1000);

  step("B forward, half speed", 0, 128, 2000);
  step("B forward, full speed", 0, 255, 2000);
  step("B backward", 0, -200, 2000);
  step("stop", 0, 0, 1000);

  step("both forward", 200, 200, 2000);
  step("spin in place", 200, -200, 2000);
  step("stop - repeating in 3 s", 0, 0, 3000);
}
