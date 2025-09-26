// Motor A (Right Motor)
#define enA 9
#define in1 8
#define in2 7

// Motor B (Left Motor)
#define enB 3
#define in3 4
#define in4 2

int baseSpeed = 200; // Normal driving speed

void setup() {
  pinMode(enA, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);

  Serial.begin(9600);
}

void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n'); // Read full command line
    command.trim();

    if (command == "F") forward();
    else if (command == "B") backward();
    else if (command == "L") turnLeftInPlace();
    else if (command == "R") turnRightInPlace();
    else if (command == "FR") forwardRight();
    else if (command == "FL") forwardLeft();
    else if (command == "BR") backwardRight();
    else if (command == "BL") backwardLeft();
    else if (command == "S") stopMotors();
  }
}

// ----------- Movement Functions -----------

void forward() {
  setMotor(enA, in1, in2, baseSpeed);
  setMotor(enB, in3, in4, baseSpeed);
}

void backward() {
  setMotor(enA, in1, in2, -baseSpeed);
  setMotor(enB, in3, in4, -baseSpeed);
}

void forwardRight() {
  setMotor(enA, in1, in2, baseSpeed * 2); // Right motor slower
  setMotor(enB, in3, in4, baseSpeed / 2);
}

void forwardLeft() {
  setMotor(enA, in1, in2, baseSpeed / 2);
  setMotor(enB, in3, in4, baseSpeed * 2); // Left motor slower
}

void backwardRight() {
  setMotor(enA, in1, in2, -(baseSpeed * 2));
  setMotor(enB, in3, in4, -(baseSpeed / 2));
}

void backwardLeft() {
  setMotor(enA, in1, in2, -(baseSpeed / 2));
  setMotor(enB, in3, in4, -(baseSpeed * 2));
}

void turnRightInPlace() {
  setMotor(enA, in1, in2, baseSpeed);
  setMotor(enB, in3, in4, -baseSpeed);
}

void turnLeftInPlace() {
  setMotor(enA, in1, in2, -baseSpeed);
  setMotor(enB, in3, in4, baseSpeed);
}

void stopMotors() {
  setMotor(enA, in1, in2, 0);
  setMotor(enB, in3, in4, 0);
}

// ----------- Helper Function -----------

void setMotor(int en, int inA, int inB, int speed) {
  if (speed > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
    analogWrite(en, speed);
  } else if (speed < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
    analogWrite(en, -speed);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    analogWrite(en, 0);
  }
}







// // Motor A (Right Motor)
// #define enA 9
// #define in1 8
// #define in2 7

// // Motor B (Left Motor)
// #define enB 3
// #define in3 4
// #define in4 2

// int speed = 200; // Motor speed (0-255)

// void setup() {
//   // Motor pins as outputs
//   pinMode(enA, OUTPUT);
//   pinMode(in1, OUTPUT);
//   pinMode(in2, OUTPUT);
//   pinMode(enB, OUTPUT);
//   pinMode(in3, OUTPUT);
//   pinMode(in4, OUTPUT);

//   Serial.begin(9600);
// }

// void loop() {
//   if (Serial.available()) {
//     char command = Serial.read();

//     switch (command) {
//       case 'f': forward(); break;
//       case 'b': backward(); break;
//       case 'l': left(); break;
//       case 'r': right(); break;
//       case 't': turnInPlace(); break;
//       case 's': stopMotors(); break;
//     }
//   }
// }

// // ----------- Movement Functions -----------

// void forward() {
//   digitalWrite(in1, HIGH);
//   digitalWrite(in2, LOW);
//   analogWrite(enA, speed);

//   digitalWrite(in3, HIGH);
//   digitalWrite(in4, LOW);
//   analogWrite(enB, speed);
// }

// void backward() {
//   digitalWrite(in1, LOW);
//   digitalWrite(in2, HIGH);
//   analogWrite(enA, speed);

//   digitalWrite(in3, LOW);
//   digitalWrite(in4, HIGH);
//   analogWrite(enB, speed);
// }

// void left() {
//   digitalWrite(in1, LOW);
//   digitalWrite(in2, LOW);
//   analogWrite(enA, 0);

//   digitalWrite(in3, HIGH);
//   digitalWrite(in4, LOW);
//   analogWrite(enB, speed);
// }

// void right() {
//   digitalWrite(in1, HIGH);
//   digitalWrite(in2, LOW);
//   analogWrite(enA, speed);

//   digitalWrite(in3, LOW);
//   digitalWrite(in4, LOW);
//   analogWrite(enB, 0);
// }

// void turnInPlace() {
//   digitalWrite(in1, HIGH);
//   digitalWrite(in2, LOW);
//   analogWrite(enA, speed);

//   digitalWrite(in3, LOW);
//   digitalWrite(in4, HIGH);
//   analogWrite(enB, speed);
// }

// void stopMotors() {
//   digitalWrite(in1, LOW);
//   digitalWrite(in2, LOW);
//   analogWrite(enA, 0);

//   digitalWrite(in3, LOW);
//   digitalWrite(in4, LOW);
//   analogWrite(enB, 0);
// }
