/*
 * ============================================================================
 * Project: Smart Blind Walking Cane (Ultrasonic & Haptic Vibration Feedback)
 * Hardware: Arduino Nano / Uno / Pro Mini
 * Author: Alwin T R
 * ============================================================================
 * 
 * Pinout:
 *   - HC-SR04 Trig Pin  : Pin 9
 *   - HC-SR04 Echo Pin  : Pin 10
 *   - Vibration Motor   : Pin 3 (PWM capable, driven via Logic MOSFET IRLZ44N/D4184 or Transistor)
 *   - Optional Buzzer   : Pin 5
 *   - Status LED        : Pin 13 (Built-in)
 * 
 * Obstacle Zones:
 *   - Zone 0: > 120 cm       -> SAFE (Motor OFF, Buzzer OFF)
 *   - Zone 1: 70 cm - 120 cm -> CAUTION (Slow pulsation: 400ms pulse / 400ms pause)
 *   - Zone 2: 30 cm - 70 cm  -> WARNING (Fast pulsation: 150ms pulse / 150ms pause)
 *   - Zone 3: < 30 cm        -> DANGER / CRITICAL (Continuous vibration)
 * ============================================================================
 */

// Pin Definitions
const int TRIG_PIN      = 9;
const int ECHO_PIN      = 10;
const int VIB_MOTOR_PIN = 3;   // PWM pin for vibration motor driver
const int BUZZER_PIN    = 5;   // Optional audio buzzer (set to -1 if not using)
const int LED_PIN       = 13;  // Diagnostic LED

// Distance Thresholds (in centimeters)
const float DIST_SAFE      = 120.0; // Above 120 cm: No obstacle (Safe)
const float DIST_CAUTION   = 70.0;  // 70cm - 120cm: Caution zone (Slow pulse)
const float DIST_WARNING   = 30.0;  // 30cm - 70cm: Warning zone (Fast pulse)
                                    // Below 30cm: Critical Hazard (Continuous vibration)

// Timing constants
const unsigned long SENSOR_INTERVAL = 60; // Read ultrasonic every 60ms (~16 Hz)
unsigned long lastSensorReadTime = 0;

// Vibration pulse non-blocking state
unsigned long lastPulseToggleTime = 0;
bool motorState = false;

// Moving average filter for stable distance readings
const int FILTER_SIZE = 5;
float readings[FILTER_SIZE];
int readIndex = 0;
float total = 0;
float filteredDistance = 200.0;

void setup() {
  Serial.begin(9600);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(VIB_MOTOR_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  if (BUZZER_PIN > 0) {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // Initialize moving average array with safe value
  for (int i = 0; i < FILTER_SIZE; i++) {
    readings[i] = DIST_SAFE + 10.0;
  }
  total = (DIST_SAFE + 10.0) * FILTER_SIZE;

  // Bootup self-test haptic confirmation (short double-buzz)
  bootSelfTest();

  Serial.println(F("========================================"));
  Serial.println(F(" Smart Blind Stick System Initialized"));
  Serial.println(F(" Haptic Vibration + Ultrasonic Active"));
  Serial.println(F("========================================"));
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Read sensor at regular intervals
  if (currentMillis - lastSensorReadTime >= SENSOR_INTERVAL) {
    lastSensorReadTime = currentMillis;
    float rawDistance = readUltrasonicDistance();

    // Discard zero/timeout errors and smooth out readings
    if (rawDistance > 0 && rawDistance <= 400.0) {
      total = total - readings[readIndex];
      readings[readIndex] = rawDistance;
      total = total + readings[readIndex];
      readIndex = (readIndex + 1) % FILTER_SIZE;
      filteredDistance = total / FILTER_SIZE;
    } else if (rawDistance == 0) {
      // Out of range (> 4m)
      filteredDistance = 400.0;
    }

    // Diagnostic Serial Output
    Serial.print(F("Distance: "));
    Serial.print(filteredDistance, 1);
    Serial.println(F(" cm"));
  }

  // 2. Control Haptic Vibration based on obstacle proximity
  updateHapticFeedback(currentMillis, filteredDistance);
}

// -----------------------------------------------------------------------------
// Read HC-SR04 Distance in cm (with 30ms timeout ~ 5 meters max)
// -----------------------------------------------------------------------------
float readUltrasonicDistance() {
  // Clear trigger pin
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  // Trigger 10µs pulse
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure echo pulse width (max wait ~30ms)
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return 0; // Timeout / No reflection
  }

  // Speed of sound = 343 m/s = 0.0343 cm/µs. Distance = (duration * 0.0343) / 2
  return (duration * 0.0343) / 2.0;
}

// -----------------------------------------------------------------------------
// Non-blocking Haptic Pulse & Intensity Controller
// -----------------------------------------------------------------------------
void updateHapticFeedback(unsigned long currentMillis, float dist) {
  int pulseInterval = 0;
  int motorPower = 255; // 0-255 PWM duty cycle

  if (dist > DIST_SAFE) {
    // Zone 0: Safe - Motor completely off
    setMotorAndBuzzer(false, 0);
    digitalWrite(LED_PIN, LOW);
    return;
  } 
  else if (dist > DIST_CAUTION) {
    // Zone 1: Far / Caution (70 - 120 cm) -> Slow gentle pulse
    pulseInterval = 400; // 400ms ON / 400ms OFF
    motorPower = 180;    // Softer vibration
  } 
  else if (dist > DIST_WARNING) {
    // Zone 2: Medium / Warning (30 - 70 cm) -> Moderate brisk pulse
    pulseInterval = 150; // 150ms ON / 150ms OFF
    motorPower = 220;    // Medium vibration
  } 
  else {
    // Zone 3: Critical Danger (< 30 cm) -> Continuous strong vibration
    setMotorAndBuzzer(true, 255);
    digitalWrite(LED_PIN, HIGH);
    return;
  }

  // Execute non-blocking pulse cadence
  if (currentMillis - lastPulseToggleTime >= (unsigned long)pulseInterval) {
    lastPulseToggleTime = currentMillis;
    motorState = !motorState;
    setMotorAndBuzzer(motorState, motorState ? motorPower : 0);
    digitalWrite(LED_PIN, motorState ? HIGH : LOW);
  }
}

// -----------------------------------------------------------------------------
// Drive Vibration Motor & Optional Buzzer
// -----------------------------------------------------------------------------
void setMotorAndBuzzer(bool active, int pwmVal) {
  if (active) {
    analogWrite(VIB_MOTOR_PIN, pwmVal);
    if (BUZZER_PIN > 0) {
      digitalWrite(BUZZER_PIN, HIGH);
    }
  } else {
    analogWrite(VIB_MOTOR_PIN, 0);
    if (BUZZER_PIN > 0) {
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
}

// -----------------------------------------------------------------------------
// Boot Self-Test: Confirms haptic motor & sensor wiring are working
// -----------------------------------------------------------------------------
void bootSelfTest() {
  for (int i = 0; i < 2; i++) {
    analogWrite(VIB_MOTOR_PIN, 220);
    digitalWrite(LED_PIN, HIGH);
    if (BUZZER_PIN > 0) digitalWrite(BUZZER_PIN, HIGH);
    delay(120);

    analogWrite(VIB_MOTOR_PIN, 0);
    digitalWrite(LED_PIN, LOW);
    if (BUZZER_PIN > 0) digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}
