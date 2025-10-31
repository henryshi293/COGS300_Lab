const int leftIR = 6; 
const int rightIR = 5;
const int enA = 9;   // Right motor speed
const int enB = 3;   // Left motor speed
const int in1 = 8;   // Right motor direction
const int in2 = 7;   // Right motor direction
const int in3 = 4;   // Left motor direction
const int in4 = 2;   // Left motor direction (MOVED from pin 2)

const int motorSpeed = 100;

void setup() {
  pinMode(leftIR, INPUT); 
  pinMode(rightIR, INPUT);

  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  Serial.begin(9600);          // Initialize serial communication at 9600 baud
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
  analogWrite(enB, abs(right));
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
  int last = 0; // last action robot takes: 0(forward), 1(left), 2(right)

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

