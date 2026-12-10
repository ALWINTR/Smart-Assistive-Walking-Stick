/*
 * ============================================================================
 * Project: Smart Blind Walking Stick (Ultrasonic + Coin Vibration Motor Only)
 * Controller: Arduino Nano (ATmega328P)
 * Pins:
 *   - HC-SR04 TRIG : Pin 9
 *   - HC-SR04 ECHO : Pin 10
 *   - Coin Motor   : Pin 3
 *   - Built-in LED : Pin 13
 * ============================================================================
 * Behavior:
 *   - Obstacle <= 15.0 cm : Coin motor vibrates continuously & LED turns ON
 *   - Obstacle > 15.0 cm  : Coin motor turns OFF & LED turns OFF
 * ============================================================================
 */

const int TRIG_PIN      = 9;   // Ultrasonic Trigger Pin
const int ECHO_PIN      = 10;  // Ultrasonic Echo Pin
const int VIB_MOTOR_PIN = 3;   // Vibration Coin Motor Pin
const int LED_PIN       = 13;  // Built-in Diagnostic LED

const float DISTANCE_THRESHOLD = 15.0; // Trigger threshold in cm

unsigned long lastReadTime = 0;
const unsigned long READ_INTERVAL = 60; // 60ms sampling rate

void setMotor(bool turnOn) {
  if (turnOn) {
    digitalWrite(VIB_MOTOR_PIN, HIGH);
    digitalWrite(LED_PIN, HIGH);
  } else {
    digitalWrite(VIB_MOTOR_PIN, LOW);
    digitalWrite(LED_PIN, LOW);
  }
}

void setup() {
  Serial.begin(9600);
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(VIB_MOTOR_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  // Initial state: OFF
  setMotor(false);

  // Bootup Self-Test: 2 quick gentle vibration buzzes
  for (int i = 0; i < 2; i++) {
    digitalWrite(VIB_MOTOR_PIN, HIGH);
    digitalWrite(LED_PIN, HIGH);
    delay(150);
    digitalWrite(VIB_MOTOR_PIN, LOW);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }

  Serial.println(F("========================================"));
  Serial.println(F(" Smart Blind Stick Initialized"));
  Serial.println(F(" Ultrasonic + Coin Vibration Motor"));
  Serial.println(F(" Threshold: 15 cm | Motor Pin 3"));
  Serial.println(F("========================================"));
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastReadTime >= READ_INTERVAL) {
    lastReadTime = currentMillis;

    // Send 10µs ultrasonic trigger pulse
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    // Measure echo pulse duration (30ms timeout ~ 5m max)
    unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
    float distance = (duration > 0) ? (duration * 0.0343) / 2.0 : 0;

    Serial.print(F("Distance: "));
    if (duration == 0 || distance > 400.0) {
      Serial.println(F("Out of range (>400 cm) | Motor: OFF"));
      setMotor(false);
    } else if (distance <= DISTANCE_THRESHOLD) {
      Serial.print(distance, 1);
      Serial.println(F(" cm | ALERT (<= 15 cm) -> MOTOR VIBRATING [***]"));
      setMotor(true);  // Obstacle <= 15cm: VIBRATE
    } else {
      Serial.print(distance, 1);
      Serial.println(F(" cm | SAFE (> 15 cm) -> MOTOR OFF"));
      setMotor(false); // Clear path: OFF
    }
  }
}
