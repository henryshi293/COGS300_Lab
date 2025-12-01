#include <Servo.h>

const int leftIR = 6; 
const int rightIR = 5;
const int enA = 9;   // Right motor speed
const int enB = 3;   // Left motor speed
const int in1 = 7;   // Right motor direction
const int in2 = 8;   // Right motor direction
const int in3 = 2;   // Left motor direction
const int in4 = 4;   // Left motor direction (MOVED from pin 2)

const int TRIG_LEFT = 10;
const int ECHO_LEFT = 12;
const int TRIG_FRONT = 11;
const int ECHO_FRONT = 13;

const int servo = A0;

enum Mode {
  LINE_FOLLOW,
  WALL_FOLLOW
};

Mode mode = LINE_FOLLOW;

// LINE FOLLOWING
int leftValue;
int rightValue;

const int motorSpeed = 55;
const float LEFT_CORRECTION = 1.3;
int last = 0; // last action robot takes: 0(forward), 1(left), 2(right)

unsigned long lastLineSeen = 0;
const unsigned long LINE_LOST_TIME = 1500;
bool lineGone = false;

// WALL FOLLOWING
const float RIGHT_MOTOR_CORRECTION = 1.2; 
const float WALL_DETECT_DISTANCE = 12.0; 
const float CORNER_DETECT_DISTANCE = 12.0; 

const int DRIVE_SPEED = 70;   // The standard forward speed.
const int TURN_SPEED = 60;  // The speed for sharp, pivoting turns.

const float SENSOR_FILTER_ALPHA = 0.4;
float leftDistance = WALL_DETECT_DISTANCE * 2;
float frontDistance = CORNER_DETECT_DISTANCE * 2;

int turnedFront = 0; 

// OBJECT DETECTING
const int LEFT_SPEED = 160;
const int RIGHT_SPEED = 200;

const int TURN_TIME = 150;
const int DRIVE_TIME = 800;

const int DETECTION_RANGE = 125; 
const int MIN_WIDTH = 2;

Servo sweepServo;
int bestAngle = -1;
int maxWidth = 0;

void setup() {
  sweepServo.attach(servo);

  pinMode(leftIR, INPUT); 
  pinMode(rightIR, INPUT);
  pinMode(TRIG_LEFT, OUTPUT); 
  pinMode(ECHO_LEFT, INPUT);
  pinMode(TRIG_FRONT, OUTPUT); 
  pinMode(ECHO_FRONT, INPUT);

  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  Serial.begin(9600);          // Initialize serial communication at 9600 baud
}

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

void drive(int leftPWM, int rightPWM) {
  int correctedRightPWM = rightPWM * RIGHT_MOTOR_CORRECTION;
  correctedRightPWM = constrain(correctedRightPWM, -255, 255);

  setMotor(enB, in3, in4, leftPWM);
  setMotor(enA, in1, in2, correctedRightPWM);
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

void move(int left, int right) {
  if (left < 0) {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  } else if (left > 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
  }

  if (right < 0) {
    digitalWrite(in3, LOW);
    digitalWrite(in4, HIGH);
  } else if (right > 0) {
    digitalWrite(in3, HIGH);
    digitalWrite(in4, LOW);
  } else {
    digitalWrite(in3, LOW);
    digitalWrite(in4, LOW);
  }

  analogWrite(enA, abs(left));
  analogWrite(enB, abs(right) * LEFT_CORRECTION);
}

void stuck(int last) {
  if (last == 0) {
    move(motorSpeed, motorSpeed);
  } else if (last == 1) {
    move(-motorSpeed, motorSpeed);
  } else {
    move(motorSpeed, -motorSpeed);
  }
}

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
    
    int dist = readDistance();
    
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


void runLine() {
  leftValue = digitalRead(leftIR);
  rightValue = digitalRead(rightIR);
  
  bool seeLine = !(leftValue == 1 && rightValue == 1);
  if (seeLine) {
    lastLineSeen = millis();
    lineGone = false;
  } else {
    if (millis() - lastLineSeen > LINE_LOST_TIME) {
      lineGone = true;
    }
  }

  if (lineGone) {
    move(0,0);
    mode = WALL_FOLLOW;
    return;
  }

  if (leftValue == 0 && rightValue == 1) {
    move(-motorSpeed, motorSpeed);
    last = 1;
  }
  else if (leftValue == 1 && rightValue == 0) {
    move(motorSpeed, -motorSpeed);
    last = 2;
  }
  else if (leftValue == 1 && rightValue == 1) {
    move(motorSpeed, motorSpeed);
    last = 0;
  }
  else{ // when stuck, slightly turn right
    stuck(last);
  }
}

void runWall() {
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

void runObject() {
  performScan();

  if (bestAngle == -1) {
    // We see nothing valid. Move forward a tiny bit to find range.
    move(255, 255);
    delay(300); 
    move(0,0);
  } else {
    // We found the cylinder!
    int error = bestAngle - 90; // Negative = Right, Positive = Left

    // ZONE 1: CENTER (Roughly ahead)
    // If it's between 75 and 105 degrees, just GO.
    if (bestAngle > 75 && bestAngle < 105) {
      move(255, 255);
      delay(DRIVE_TIME); 
      move(0,0);
    }
    // ZONE 2: LEFT
    else if (bestAngle >= 105) {
      move(-255, 255);
      delay(TURN_TIME); 
      move(0,0);
    }
    // ZONE 3: RIGHT
    else if (bestAngle <= 75) {
      move(255, -255);
      delay(TURN_TIME); 
      move(0,0);
    }
  }
  delay(200); // Brief pause before next scan
}


void loop() {
  if (mode == LINE_FOLLOW) {runLine();}
  else if (mode == WALL_FOLLOW) {
    leftValue = digitalRead(leftIR);
    rightValue = digitalRead(rightIR);

    if (leftValue == 0 || rightValue == 0) {
      // KICKSTART
      move(255,255);
      delay(1500);
      move(0,0);
      delay(500);

      runObject();
    } else {
      move(-motorSpeed, motorSpeed);
      delay(300);
      move(motorSpeed, motorSpeed);
      delay(300);
      runWall();
    }
    return;
  }
}
