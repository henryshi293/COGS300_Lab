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

void loop() {
  int leftValue = digitalRead(leftIR);
  int rightValue = digitalRead(rightIR);

  move(leftValue, rightValue);
}

void forward() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void turnLeft() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void turnRight() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void stop() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
} 

void move(int left, int right) {
  analogWrite(enA, motorSpeed);
  analogWrite(enB, motorSpeed);

  if (left == 0 && right == 1) {turnRight();}
  else if (left == 1 && right == 0) {turnLeft();}
  else if (left == 1 && right == 1) {forward();}
  else{stop();}
}
