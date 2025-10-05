// ---------------------------
// Lab 04: RC + Telemetry Rig
// (Polling encoders on current wiring: L=11, R=6)
// ---------------------------

// ========= Pin Map (UNO/Nano) =========
// Encoders (POLLED as digital inputs)
#define ENC_L 11     // Left encoder digital OUT -> D11  (keep your wiring)
#define ENC_R 6      // Right encoder digital OUT -> D6  (keep your wiring)

// Motor A = RIGHT motor  (unchanged)
#define EN_R 9
#define IN_R1 8
#define IN_R2 7

// Motor B = LEFT motor   (unchanged)
#define EN_L 3
#define IN_L1 4
#define IN_L2 2

// ========= Robot Params (EDIT THESE) =========
int baseSpeed = 200;                 // default PWM (0–255)
const int TELEMETRY_HZ = 50;         // CSV rate
const int PULSES_PER_REV = 20;       // encoder ticks per wheel rev
const float WHEEL_DIAMETER_MM = 65.0;
const float GEAR_RATIO = 1.0;        // >1 if encoder is before gearbox

// ========= Derived =========
const float WHEEL_CIRC_MM = WHEEL_DIAMETER_MM * 3.14159265f;
const unsigned long TELEMETRY_PERIOD_MS = 1000UL / TELEMETRY_HZ;

// ========= Encoder State (polled) =========
volatile long ticksL = 0;
volatile long ticksR = 0;
int prevL = HIGH, prevR = HIGH;      // for edge detection with INPUT_PULLUP

// For speed estimate
long lastTicksL = 0;
long lastTicksR = 0;

// ========= Command/drive state =========
String currentCmd = "S";
int pwmL = 0, pwmR = 0;

// ========= Motor helpers =========
void setMotor(int en, int inA, int inB, int speedPWM) {
  speedPWM = constrain(speedPWM, -255, 255);
  if (speedPWM > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
    analogWrite(en, speedPWM);
  } else if (speedPWM < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
    analogWrite(en, -speedPWM);
  } else {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    analogWrite(en, 0);
  }
}

void drive(int leftPWM, int rightPWM, const String &cmdTag) {
  pwmL = constrain(leftPWM, -255, 255);
  pwmR = constrain(rightPWM, -255, 255);
  setMotor(EN_L, IN_L1, IN_L2, pwmL);
  setMotor(EN_R, IN_R1, IN_R2, pwmR);
  currentCmd = cmdTag;
}

// ========= Movements =========
void forward(int s)          { drive( s,  s,  "F");  }
void backward(int s)         { drive(-s, -s,  "B");  }
void turnRightInPlace(int s) { drive( s, -s, "R");   }
void turnLeftInPlace(int s)  { drive(-s,  s, "L");   }
void forwardRight(int s)     { drive( s/2,  s*2, "FR"); }
void forwardLeft(int s)      { drive( s*2,  s/2, "FL"); }
void backwardRight(int s)    { drive(-(s/2), -(s*2), "BR"); }
void backwardLeft(int s)     { drive(-(s*2), -(s/2), "BL"); }
void stopMotors()            { drive(0, 0, "S"); }

// ========= Command parsing =========
// Accepts: "F", "F 180", "FR", "S", "SPEED 150", etc.
void handleCommandLine(String line) {
  line.trim();
  line.toUpperCase();
  if (line.length() == 0) return;

  int spd = baseSpeed;
  int spaceIdx = line.indexOf(' ');
  String cmd = (spaceIdx == -1) ? line : line.substring(0, spaceIdx);
  if (spaceIdx != -1) {
    String arg = line.substring(spaceIdx + 1);
    int v = arg.toInt();
    if (v > 0 && v <= 255) spd = v;
  }

  if      (cmd == "F")  forward(spd);
  else if (cmd == "B")  backward(spd);
  else if (cmd == "L")  turnLeftInPlace(spd);
  else if (cmd == "R")  turnRightInPlace(spd);
  else if (cmd == "FR") forwardRight(spd);
  else if (cmd == "FL") forwardLeft(spd);
  else if (cmd == "BR") backwardRight(spd);
  else if (cmd == "BL") backwardLeft(spd);
  else if (cmd == "S")  stopMotors();
  else if (cmd == "SPEED" && spaceIdx != -1) { baseSpeed = spd; }
  else { stopMotors(); }
}

// ========= Telemetry =========
void printCSVHeader() {
  Serial.println(F("t_ms,ticksL,ticksR,spdL_mm_s,spdR_mm_s,cmd,pwmL,pwmR"));
}

void printTelemetry(unsigned long nowMs) {
  long tL = ticksL;
  long tR = ticksR;

  long dL = tL - lastTicksL;
  long dR = tR - lastTicksR;

  float pulsesPerWheelRev = (float)PULSES_PER_REV * GEAR_RATIO;
  float revsL = dL / pulsesPerWheelRev;
  float revsR = dR / pulsesPerWheelRev;

  float dt_s = TELEMETRY_PERIOD_MS / 1000.0f;
  float spdL_mm_s = (revsL * WHEEL_CIRC_MM) / dt_s;
  float spdR_mm_s = (revsR * WHEEL_CIRC_MM) / dt_s;

  Serial.print(nowMs); Serial.print(',');
  Serial.print(tL);    Serial.print(',');
  Serial.print(tR);    Serial.print(',');
  Serial.print(spdL_mm_s, 3); Serial.print(',');
  Serial.print(spdR_mm_s, 3); Serial.print(',');
  Serial.print(currentCmd);   Serial.print(',');
  Serial.print(pwmL);  Serial.print(',');
  Serial.println(pwmR);

  lastTicksL = tL;
  lastTicksR = tR;
}

// ========= Encoder polling =========
// Count BOTH edges. If your module’s logic is inverted, set INVERT_* to 1.
#define INVERT_L 0
#define INVERT_R 0

inline int readEncL() { int v = digitalRead(ENC_L); return INVERT_L ? !v : v; }
inline int readEncR() { int v = digitalRead(ENC_R); return INVERT_R ? !v : v; }

void pollEncoders() {
  int curL = readEncL();
  int curR = readEncR();
  if (curL != prevL) { ticksL++; prevL = curL; }
  if (curR != prevR) { ticksR++; prevR = curR; }
}

void setup() {
  // Motors
  pinMode(EN_L, OUTPUT); pinMode(IN_L1, OUTPUT); pinMode(IN_L2, OUTPUT);
  pinMode(EN_R, OUTPUT); pinMode(IN_R1, OUTPUT); pinMode(IN_R2, OUTPUT);
  stopMotors();

  // Encoders (polled)
  pinMode(ENC_L, INPUT_PULLUP);
  pinMode(ENC_R, INPUT_PULLUP);
  prevL = readEncL();
  prevR = readEncR();

  Serial.begin(115200);
  // Don’t block on while(!Serial); it can hang on some boards
  printCSVHeader();
}

void loop() {
  // Process any incoming commands
  while (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    handleCommandLine(line);
  }

  // Poll encoders as fast as possible
  pollEncoders();

  // Telemetry @ fixed rate
  static unsigned long lastT = 0;
  unsigned long now = millis();
  if (now - lastT >= TELEMETRY_PERIOD_MS) {
    lastT = now;
    printTelemetry(now);
  }
}
