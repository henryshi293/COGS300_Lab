// Pin Definitions
// L298N Motor Controller
const int ENA = 9;   // Right motor speed
const int ENB = 6;   // Left motor speed
const int IN1 = 8;   // Right motor direction
const int IN2 = 7;   // Right motor direction
const int IN3 = 4;   // Left motor direction
const int IN4 = 5;   // Left motor direction

// Encoders
const int RIGHT_ENCODER = 2;
const int LEFT_ENCODER = 3;

// Ultrasonic Sensor
const int TRIG = 12;
const int ECHO = 13;

// Constants
const float TARGET_DISTANCE = 25.0;  // Target distance in cm
const int BASE_SPEED = 50;          // Base speed for motors
const int TURN_SPEED = 60;          // Speed when turning

// Movement parameters
const int FORWARD_TICKS = 100;        // Ticks to move forward each cycle (20 ticks = 1 rotation)
const int TURN_90_TICKS = 15;        // Ticks for 90 degree turn (ADJUST THIS - start with ~2 rotations)

// Encoder variables
volatile long rightEncoderCount = 0;
volatile long leftEncoderCount = 0;

void setup() {
  // Initialize serial communication
  Serial.begin(9600);
  
  // Set up motor pins
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // Set up encoder pins
  pinMode(RIGHT_ENCODER, INPUT);
  pinMode(LEFT_ENCODER, INPUT);
  
  // Attach interrupts for encoders
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENCODER), rightEncoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(LEFT_ENCODER), leftEncoderISR, CHANGE);
  
  // Set up ultrasonic pins
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  
  // Start with motors off
  stopMotors();
  
  Serial.println("Robot initialized with tick-based control");
}

void loop() {
  // Measure distance
  float distance = getDistance();
  
  // Print distance for monitoring
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
  
  // Decision logic
  if (distance > TARGET_DISTANCE) {
    // Too far - move forward with synchronized ticks
    moveForwardTicks(FORWARD_TICKS);
    Serial.println("Status: Moving forward");
  } else {
    // Wall detected - stop and turn left
    Serial.println("Status: WALL DETECTED!");
    stopMotors();
    delay(500);  // Brief pause
    
    Serial.println("Status: Turning left 90 degrees");
    turnLeft90Ticks();
    
    delay(500);  // Brief pause after turn
  }
  
  // Small delay for stability
  delay(50);
}

// Interrupt service routine for right encoder
void rightEncoderISR() {
  rightEncoderCount++;
}

// Interrupt service routine for left encoder
void leftEncoderISR() {
  leftEncoderCount++;
}

// Function to get distance from ultrasonic sensor
float getDistance() {
  // Clear the trigger
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  
  // Send 10 microsecond pulse
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  
  // Read the echo pin
  long duration = pulseIn(ECHO, HIGH, 30000);  // Timeout after 30ms
  
  // Calculate distance in cm
  float distance = duration * 0.0343 / 2.0;
  
  // Handle invalid readings
  if (distance == 0 || distance > 400) {
    distance = 400;  // Return max distance if no object detected
  }
  
  return distance;
}

// Function to move forward for a specific number of ticks
void moveForwardTicks(int targetTicks) {
  // Reset encoder counts
  rightEncoderCount = 0;
  leftEncoderCount = 0;
  
  // Start both motors
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  
  int rightSpeed = BASE_SPEED;
  int leftSpeed = BASE_SPEED;
  
  // Move until both wheels reach target ticks
  while (rightEncoderCount < targetTicks || leftEncoderCount < targetTicks) {
    
    // Slow down or stop right motor if it's ahead
    if (rightEncoderCount >= targetTicks) {
      analogWrite(ENA, 0);  // Stop right motor
    } else if (rightEncoderCount > leftEncoderCount + 3) {
      analogWrite(ENA, rightSpeed - 30);  // Slow down right motor
    } else if (rightEncoderCount < leftEncoderCount - 3) {
      analogWrite(ENA, min(rightSpeed + 30, 200));  // Speed up right motor
    } else {
      analogWrite(ENA, rightSpeed);  // Normal speed
    }
    
    // Slow down or stop left motor if it's ahead
    if (leftEncoderCount >= targetTicks) {
      analogWrite(ENB, 0);  // Stop left motor
    } else if (leftEncoderCount > rightEncoderCount + 3) {
      analogWrite(ENB, leftSpeed - 30);  // Slow down left motor
    } else if (leftEncoderCount < rightEncoderCount - 3) {
      analogWrite(ENB, min(leftSpeed + 30, 200));  // Speed up left motor
    } else {
      analogWrite(ENB, leftSpeed);  // Normal speed
    }
    
    // Small delay for stability
    delay(10);
  }
  
  // Stop both motors
  stopMotors();
  
  Serial.print("Forward complete - Right: ");
  Serial.print(rightEncoderCount);
  Serial.print(" | Left: ");
  Serial.println(leftEncoderCount);
}

// Function to turn left 90 degrees using encoder ticks
void turnLeft90Ticks() {
  // Reset encoder counts
  rightEncoderCount = 0;
  leftEncoderCount = 0;
  
  // Right motor forward, left motor backward for pivot turn
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  
  int rightSpeed = TURN_SPEED;
  int leftSpeed = TURN_SPEED;
  
  // Turn until both wheels reach target ticks
  while (rightEncoderCount < TURN_90_TICKS || leftEncoderCount < TURN_90_TICKS) {
    
    // Adjust right motor
    if (rightEncoderCount >= TURN_90_TICKS) {
      analogWrite(ENA, 0);
    } else if (rightEncoderCount > leftEncoderCount + 3) {
      analogWrite(ENA, rightSpeed - 30);
    } else if (rightEncoderCount < leftEncoderCount - 3) {
      analogWrite(ENA, min(rightSpeed + 30, 200));
    } else {
      analogWrite(ENA, rightSpeed);
    }
    
    // Adjust left motor
    if (leftEncoderCount >= TURN_90_TICKS) {
      analogWrite(ENB, 0);
    } else if (leftEncoderCount > rightEncoderCount + 3) {
      analogWrite(ENB, leftSpeed - 30);
    } else if (leftEncoderCount < rightEncoderCount - 3) {
      analogWrite(ENB, min(leftSpeed + 30, 200));
    } else {
      analogWrite(ENB, leftSpeed);
    }
    
    delay(10);
  }
  
  // Stop both motors
  stopMotors();
  
  Serial.print("Turn complete - Right: ");
  Serial.print(rightEncoderCount);
  Serial.print(" | Left: ");
  Serial.println(leftEncoderCount);
}

// Function to stop motors
void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(ENA, 0);
  
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENB, 0);
}
