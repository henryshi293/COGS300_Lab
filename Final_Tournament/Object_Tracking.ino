#include <Servo.h>

// --- PIN DEFINITIONS (Verified: A=Left, B=Right) ---
const int trigPin = 11;
const int echoPin = 13;
const int servoPin = A0;

// MOTOR A (LEFT WHEEL)
const int enA = 9;   
const int in1 = 7;   
const int in2 = 8;   

// MOTOR B (RIGHT WHEEL)
const int enB = 3;   
const int in3 = 2;   
const int in4 = 4;   

// --- TUNING (SIMPLE CONTROLS) ---

// 1. SPEED (If it's too slow, increase these numbers up to 255)
//    We give the Right motor more power because it's weaker.
const int LEFT_SPEED = 160;   
const int RIGHT_SPEED = 200;  

// 2. TURN DURATION (How long to spin)
//    Keep this SMALL to prevent "Over Turning"
const int TURN_TIME = 150;    // 0.15 seconds

// 3. FORWARD DURATION (How long to drive when target is found)
const int DRIVE_TIME = 800;  // 1.0 second

// 4. ARENA FILTERS
const int DETECTION_RANGE = 125; // 1.5 Meters
const int MIN_WIDTH = 2;         // Ignore thin poles (noise)

Servo sweepServo;

// Global variables to store scan results
int bestAngle = -1;
int maxWidth = 0;

void setup() {
  Serial.begin(9600);
  sweepServo.attach(servoPin);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(enA, OUTPUT);  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);  pinMode(in4, OUTPUT);

  stopMotors();
  sweepServo.write(90);
  
  // --- KICKSTART ---
  // Drive blindly into the arena for 1.5s
  Serial.println("KICKSTART: GO!");
  forward();
  delay(1500); 
  stopMotors();
  delay(500);
}

void loop() {
  // 1. SCAN
  Serial.println("Scanning...");
  performScan();

  // 2. DECIDE & MOVE
  if (bestAngle == -1) {
    // We see nothing valid. Move forward a tiny bit to find range.
    Serial.println("Lost -> Creep");
    forward();
    delay(300); 
    stopMotors();
  }
  else {
    // We found the cylinder!
    int error = bestAngle - 90; // Negative = Right, Positive = Left
    
    Serial.print("Target at: "); Serial.println(bestAngle);

    // ZONE 1: CENTER (Roughly ahead)
    // If it's between 75 and 105 degrees, just GO.
    if (bestAngle > 75 && bestAngle < 105) {
      Serial.println("Target Ahead -> CHARGE!");
      forward();
      delay(DRIVE_TIME); 
      stopMotors();
    }
    // ZONE 2: LEFT
    else if (bestAngle >= 105) {
      Serial.println("Target Left -> Tap Left");
      hardLeft();
      delay(TURN_TIME); 
      stopMotors();
    }
    // ZONE 3: RIGHT
    else if (bestAngle <= 75) {
      Serial.println("Target Right -> Tap Right");
      hardRight();
      delay(TURN_TIME); 
      stopMotors();
    }
  }
  
  delay(200); // Brief pause before next scan
}

// --- SIMPLE SCAN FUNCTION ---
void performScan() {
  // Reset variables
  bestAngle = -1;
  maxWidth = 0;
  
  int currentWidth = 0;
  int startAngle = 0;
  bool seeingObject = false;

  // Sweep from 20 to 160
  for (int angle = 20; angle <= 160; angle += 5) {
    sweepServo.write(angle);
    delay(50); // Fast scan
    
    int dist = getDistance();
    
    // IS THERE AN OBJECT?
    if (dist > 0 && dist < DETECTION_RANGE) {
      if (!seeingObject) {
        seeingObject = true;
        startAngle = angle;
        currentWidth = 1;
      } else {
        currentWidth++; // It's getting wider
      }
    } 
    // SPACE DETECTED (Object ended)
    else {
      if (seeingObject) {
        // Compare this object to the best one we found so far
        if (currentWidth > MIN_WIDTH && currentWidth > maxWidth) {
          maxWidth = currentWidth;
          // Calculate Center
          bestAngle = startAngle + (currentWidth * 5 / 2); 
        }
        seeingObject = false; // Reset
        currentWidth = 0;
      }
    }
  }
  
  // Check if an object was cut off at the end (160 degrees)
  if (seeingObject) {
    if (currentWidth > MIN_WIDTH && currentWidth > maxWidth) {
      bestAngle = startAngle + (currentWidth * 5 / 2);
    }
  }
  
  sweepServo.write(90); // Look straight
}

// --- SENSOR ---
long getDistance() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 6000); // Very short timeout
  if (duration == 0) return 999; 
  return duration * 0.034 / 2;
}

// --- MOTORS ---
void forward() {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW); analogWrite(enA, LEFT_SPEED);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW); analogWrite(enB, RIGHT_SPEED);
}

void hardLeft() {
  digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); analogWrite(enA, LEFT_SPEED);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);  analogWrite(enB, RIGHT_SPEED);
}

void hardRight() {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW); analogWrite(enA, LEFT_SPEED);
  digitalWrite(in3, LOW);  digitalWrite(in4, HIGH); analogWrite(enB, RIGHT_SPEED);
}

void stopMotors() {
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
  analogWrite(enA, 0); analogWrite(enB, 0);
}
