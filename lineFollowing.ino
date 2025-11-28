const int leftIR = 6; 
const int rightIR = 5;
const int enA = 9;   // Right motor speed
const int enB = 3;   // Left motor speed
const int in1 = 7;   // Right motor direction
const int in2 = 8;   // Right motor direction
const int in3 = 2;   // Left motor direction
const int in4 = 4;   // Left motor direction

const int motorSpeed = 55;

// --- MOTOR BALANCE FIX ---
// Since Left motor is stronger, we reduce it to 85% power.
// If it still pulls Right, lower this (e.g., 0.80).
// If it starts pulling Left, raise this (e.g., 0.90).
const float LEFT_CORRECTION = 1.3; 

void setup() {
  pinMode(leftIR, INPUT); 
  pinMode(rightIR, INPUT);

  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  Serial.begin(9600);          
}

void move(int left, int right) {
  // Logic for Right Motor (controlled by 'left' argument in your code structure)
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

  // Logic for Left Motor (controlled by 'right' argument in your code structure)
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

  // --- APPLYING THE BALANCE FIX HERE ---
  analogWrite(enA, abs(left)); // Right motor gets full power
  
  // Left motor gets reduced power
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

void loop() {
  int leftValue = digitalRead(leftIR);
  int rightValue = digitalRead(rightIR);
  static int last = 0; // Changed to static so it remembers between loops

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
  else{ 
    stuck(last);
  }
}
