// ================== MOTOR PINS (Your configuration) ==================
#define EN_R 9
#define IN_R1 7
#define IN_R2 8

#define EN_L 3
#define IN_L1 2
#define IN_L2 4

// ================== ULTRASONIC PINS ==================
#define TRIG_LEFT 10
#define ECHO_LEFT 12
#define TRIG_FRONT 11
#define ECHO_FRONT 13

// ================== TUNING PARAMETERS (Keep these simple) ==================

// --- Motor Calibration ---
// The value you found from your straight-line test.
const float RIGHT_MOTOR_CORRECTION = 1.2; 

// --- Sensor Thresholds ---
// If left sensor reads less than this, we are "following a wall".
const float WALL_DETECT_DISTANCE = 12.0; 
// If front sensor reads less than this, we must turn to avoid collision.
const float CORNER_DETECT_DISTANCE = 12.0; 

// --- Speeds ---
const int DRIVE_SPEED = 70;   // The standard forward speed.
const int TURN_SPEED = 60;  // The speed for sharp, pivoting turns.

// --- Sensor Filtering ---
const float SENSOR_FILTER_ALPHA = 0.4;
float leftDistance = WALL_DETECT_DISTANCE * 2;
float frontDistance = CORNER_DETECT_DISTANCE * 2;

int turnedFront = 0; 


// ================== MOTOR CONTROL FUNCTIONS ==================
void setMotor(int en, int inA, int inB, int speedPWM) {
  speedPWM = constrain(speedPWM, -255, 255);
  if (speedPWM > 0) {
    digitalWrite(inA, HIGH); digitalWrite(inB, LOW);
    analogWrite(en, speedPWM);
  } else if (speedPWM < 0) {
    digitalWrite(inA, LOW); digitalWrite(inB, HIGH);
    analogWrite(en, -speedPWM);
  } else {
    digitalWrite(inA, LOW); digitalWrite(inB, LOW);
    analogWrite(en, 0);
  }
}

// This drive function automatically applies your motor correction
void drive(int leftPWM, int rightPWM) {
  int correctedRightPWM = rightPWM * RIGHT_MOTOR_CORRECTION;
  correctedRightPWM = constrain(correctedRightPWM, -255, 255);

  setMotor(EN_L, IN_L1, IN_L2, leftPWM);
  setMotor(EN_R, IN_R1, IN_R2, correctedRightPWM);
}

// ================== ULTRASONIC SENSOR FUNCTION ==================
float readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 40000);
  float dist = duration * 0.034 / 2.0;
  return (dist == 0 || dist > 400) ? 400.0 : dist;
}

// ================== SETUP ==================
void setup() {
  pinMode(EN_L, OUTPUT); pinMode(IN_L1, OUTPUT); pinMode(IN_L2, OUTPUT);
  pinMode(EN_R, OUTPUT); pinMode(IN_R1, OUTPUT); pinMode(IN_R2, OUTPUT);
  pinMode(TRIG_LEFT, OUTPUT); pinMode(ECHO_LEFT, INPUT);
  pinMode(TRIG_FRONT, OUTPUT); pinMode(ECHO_FRONT, INPUT);
  
  Serial.begin(9600);
  delay(1000);
}

// ================== MAIN LOOP (Simple Reactive Logic) ==================
void loop() {
  // --- 1. SENSE ---
  // Read the raw sensor values.
  float leftRaw = readDistance(TRIG_LEFT, ECHO_LEFT);
  float frontRaw = readDistance(TRIG_FRONT, ECHO_FRONT);
  
  // Apply a simple filter to stabilize the readings.
  leftDistance = (SENSOR_FILTER_ALPHA * leftRaw) + ((1.0 - SENSOR_FILTER_ALPHA) * leftDistance);
  frontDistance = (SENSOR_FILTER_ALPHA * frontRaw) + ((1.0 - SENSOR_FILTER_ALPHA) * frontDistance);

  // --- 2. ACT ---
  // Check the three rules in order of priority.
  
  // PRIORITY 1: Front is blocked (Inside Corner or Obstacle)
  if (frontDistance < CORNER_DETECT_DISTANCE) {
    // Action: Stop briefly and make a sharp right turn.
    drive(0, 0);
    delay(100);
    // With your pins, (Left_Backward, Right_Forward) is a RIGHT turn.
    drive(-TURN_SPEED, TURN_SPEED); 
    delay(450); // Turn duration - adjust for a 90-degree turn
    
  } 
  
  // PRIORITY 2: Wall on left, front is clear (Normal Wall Following)
  else if (leftDistance < WALL_DETECT_DISTANCE) {
    // Action: Drive straight ahead.
    drive(DRIVE_SPEED, DRIVE_SPEED);
  } 
  
  // PRIORITY 3: No walls nearby (Outside Corner or Open Space)
  else {
    // Action: Make a gentle left turn to find the wall again.
    // By keeping forward momentum, this handles outside corners smoothly.
    drive(DRIVE_SPEED, DRIVE_SPEED * 0.25); 
  }
}
