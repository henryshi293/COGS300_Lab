// Pin Definitions
// L298N Motor Controller
const int ENA = 9;   // Right motor speed
const int ENB = 6;   // Left motor speed (MOVED from pin 3)
const int IN1 = 8;   // Right motor direction
const int IN2 = 7;   // Right motor direction
const int IN3 = 4;   // Left motor direction
const int IN4 = 5;   // Left motor direction (MOVED from pin 2)

// Encoders
const int RIGHT_ENCODER = 2;  // MOVED to interrupt pin
const int LEFT_ENCODER = 3;   // MOVED to interrupt pin

// Ultrasonic Sensors
const int TRIG_FRONT = 12;      // Front sensor trigger
const int ECHO_FRONT = 13;      // Front sensor echo
const int TRIG_SIDE = 10;       // Side (left) sensor trigger
const int ECHO_SIDE = 11;       // Side (left) sensor echo

// Constants
const float TARGET_DISTANCE = 20.0;  // Target distance from front wall in cm
const float WALL_DISTANCE = 15;    // Target distance from side wall in cm
const int BASE_SPEED = 75;          // Base speed for motors
const int TURN_SPEED = 90;          // Speed when turning

// Movement parameters
const int FORWARD_TICKS = 100;       // Ticks to move forward each cycle
const int TURN_90_TICKS = 15;        // Ticks for 90 degree turn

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
  pinMode(TRIG_FRONT, OUTPUT);
  pinMode(ECHO_FRONT, INPUT);
  pinMode(TRIG_SIDE, OUTPUT);
  pinMode(ECHO_SIDE, INPUT);
  
  // Start with motors off
  stopMotors();
  
  Serial.println("Robot initialized with wall following (right turns)");
}

void loop() {
  // Measure distances
  float frontDistance = getDistanceFront();
  float sideDistance = getDistanceSide();
  
  // Print distances for monitoring
  Serial.print("Front: ");
  Serial.print(frontDistance);
  Serial.print(" cm | Side: ");
  Serial.print(sideDistance);
  Serial.println(" cm");
  
  // Decision logic
  if (frontDistance > TARGET_DISTANCE) {
    // No wall in front - move forward while following side wall
    moveForwardWithWallFollow(FORWARD_TICKS, sideDistance);
    Serial.println("Status: Following wall");
  } else {
    // Wall detected in front - stop and turn right
    Serial.println("Status: WALL DETECTED!");
    stopMotors();
    delay(500);  // Brief pause
    
    Serial.println("Status: Turning right 90 degrees");
    turnRight90Ticks();
    
    delay(500);  // Brief pause after turn
  }
  
  // Small delay for stability
  delay(20);
}

// Interrupt service routine for right encoder
void rightEncoderISR() {
  rightEncoderCount++;
}

// Interrupt service routine for left encoder
void leftEncoderISR() {
  leftEncoderCount++;
}

// Function to get distance from front ultrasonic sensor
float getDistanceFront() {
  return getDistance(TRIG_FRONT, ECHO_FRONT);
}

// Function to get distance from side ultrasonic sensor
float getDistanceSide() {
  return getDistance(TRIG_SIDE, ECHO_SIDE);
}

// Generic function to get distance from ultrasonic sensor
float getDistance(int trigPin, int echoPin) {
  // Clear the trigger
  digitalWrite(trigPin, LOW);
  delayMicroseconds(5);
  
  // Send 10 microsecond pulse
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Wait a bit before reading
  delayMicroseconds(2);
  
  // Read the echo pin with longer timeout
  long duration = pulseIn(echoPin, HIGH, 50000);
  
  // Calculate distance in cm
  float distance = duration * 0.0343 / 2.0;
  
  // Handle invalid readings - must be at least 2cm to be valid
  if (duration < 100 || distance > 400) {
    distance = 400;  // Return max distance if no valid object detected
  }
  
  return distance;
}

// Function to move forward while following the wall
void moveForwardWithWallFollow(int targetTicks, float sideDistance) {
  // Reset encoder counts
  rightEncoderCount = 0;
  leftEncoderCount = 0;
  
  // Handle invalid side sensor readings
  if (sideDistance < 5 || sideDistance > 100) {
    // Invalid reading - just go straight
    sideDistance = WALL_DISTANCE;
  }
  
  // Calculate wall following correction
  float wallError = sideDistance - WALL_DISTANCE;
  int correction = constrain(wallError * 3, -15, 15);
  
  // Adjust target ticks for each wheel based on wall distance
  int rightTarget = targetTicks;
  int leftTarget = targetTicks;
  
  // If too far from wall (wallError > 0), turn slightly right (left wheel goes more)
  // If too close to wall (wallError < 0), turn slightly left (right wheel goes more)
  if (wallError > 2) {  // Too far from wall
    leftTarget += correction;  // Left wheel does more to turn right toward wall
  } else if (wallError < -2) {  // Too close to wall
    rightTarget -= correction;  // Right wheel does more to turn left away from wall
  }
  
  // Constrain targets to reasonable values
  rightTarget = constrain(rightTarget, 5, FORWARD_TICKS + 20);
  leftTarget = constrain(leftTarget, 5, FORWARD_TICKS + 20);
  
  // Start both motors
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  
  int rightSpeed = BASE_SPEED;
  int leftSpeed = BASE_SPEED;
  
  // Move until both wheels reach their target ticks
  while (rightEncoderCount < rightTarget || leftEncoderCount < leftTarget) {
    
    // CHECK FOR FRONT WALL DURING MOVEMENT - emergency stop
    float frontCheck = getDistanceFront();
    if (frontCheck <= TARGET_DISTANCE) {
      stopMotors();
      Serial.println("Emergency stop - wall detected during movement!");
      return;  // Exit function immediately
    }
    
    // Adjust right motor
    if (rightEncoderCount >= rightTarget) {
      analogWrite(ENA, 0);
    } else if (rightEncoderCount > leftEncoderCount + 3) {
      analogWrite(ENA, rightSpeed - 30);
    } else if (rightEncoderCount < leftEncoderCount - 3) {
      analogWrite(ENA, min(rightSpeed + 30, 220));
    } else {
      analogWrite(ENA, rightSpeed);
    }
    
    // Adjust left motor
    if (leftEncoderCount >= leftTarget) {
      analogWrite(ENB, 0);
    } else if (leftEncoderCount > rightEncoderCount + 3) {
      analogWrite(ENB, leftSpeed - 30);
    } else if (leftEncoderCount < rightEncoderCount - 3) {
      analogWrite(ENB, min(leftSpeed + 30, 220));
    } else {
      analogWrite(ENB, leftSpeed);
    }
    
    delay(20);
  }
  
  // Stop both motors
  stopMotors();
  
  Serial.print("Wall follow - Right: ");
  Serial.print(rightEncoderCount);
  Serial.print(" | Left: ");
  Serial.print(leftEncoderCount);
  Serial.print(" | Wall error: ");
  Serial.println(wallError);
}

// Function to turn right 90 degrees using encoder ticks
void turnRight90Ticks() {
  // Reset encoder counts
  rightEncoderCount = 0;
  leftEncoderCount = 0;
  
  // Left motor forward, right motor backward for pivot turn right
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  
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
      analogWrite(ENA, min(rightSpeed + 30, 220));
    } else {
      analogWrite(ENA, rightSpeed);
    }
    
    // Adjust left motor
    if (leftEncoderCount >= TURN_90_TICKS) {
      analogWrite(ENB, 0);
    } else if (leftEncoderCount > rightEncoderCount + 3) {
      analogWrite(ENB, leftSpeed - 30);
    } else if (leftEncoderCount < rightEncoderCount - 3) {
      analogWrite(ENB, min(leftSpeed + 30, 220));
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
