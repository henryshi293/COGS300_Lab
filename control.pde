import processing.serial.*;

Serial myPort;

boolean forward=false, backward=false, left=false, right=false;

void setup() {
  size(400, 200);
  printArray(Serial.list());
  myPort = new Serial(this, Serial.list()[4
  ], 9600);
}

void draw() {
  background(200);
  fill(0);
  textSize(20);
  text("Hold keys:\nW=Forward, S=Backward, A=Left, D=Right\nSpace=Stop\nNow supports combos (W+D = forward-right)", 20, 100);

  sendCommand();
}

void keyPressed() {
  if (key == 'w' || key == 'W') forward = true;
  if (key == 's' || key == 'S') backward = true;
  if (key == 'a' || key == 'A') left = true;
  if (key == 'd' || key == 'D') right = true;
  if (key == ' ') stopAll();
}

void keyReleased() {
  if (key == 'w' || key == 'W') forward = false;
  if (key == 's' || key == 'S') backward = false;
  if (key == 'a' || key == 'A') left = false;
  if (key == 'd' || key == 'D') right = false;
  if (!forward && !backward && !left && !right) sendCommand(); // stop if nothing pressed
}

void sendCommand() {
  String cmd = "S"; // default stop

  if (forward && right) cmd = "FR";
  else if (forward && left) cmd = "FL";
  else if (backward && right) cmd = "BR";
  else if (backward && left) cmd = "BL";
  else if (forward) cmd = "F";
  else if (backward) cmd = "B";
  else if (right) cmd = "R";
  else if (left) cmd = "L";

  myPort.write(cmd + "\n");  // send to Arduino
}

void stopAll() {
  forward = backward = left = right = false;
  myPort.write("S\n");
}
