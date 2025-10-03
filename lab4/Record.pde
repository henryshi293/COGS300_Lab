// Processing 4.x
// Minimal drive + robust ticks recorder (writes ticksL,ticksR continuously)

import processing.serial.*;
import java.text.SimpleDateFormat;
import java.util.Date;

Serial port;

// ---- CONFIG ----
final int BAUD = 115200;   // must match Arduino
int PORT_INDEX = 3;        // set after checking Serial.list() printed in console

// ---- DRIVE STATE ----
boolean up=false, down=false, leftKey=false, rightKey=false;

// ---- LOGGING ----
PrintWriter out;
int rows = 0;
String outName = "";

// ---- HEADER MAPPING ----
boolean headerParsed = false;
int idxTicksL = -1, idxTicksR = -1;

// ---- last good values (for on-screen debug only) ----
long lastL = 0, lastR = 0;

void setup() {
  size(620, 170);
  textSize(14);

  println("Available ports:");
  printArray(Serial.list());
  // >>> Set PORT_INDEX above to the correct index from the list.

  port = new Serial(this, Serial.list()[PORT_INDEX], BAUD);
  port.clear();
  port.bufferUntil('\n');  // deliver complete lines

  String stamp = new SimpleDateFormat("yyyyMMdd_HHmmss").format(new Date());
  outName = "ticks_only_" + stamp + ".csv";
  out = createWriter(outName);
  out.println("ticksL,ticksR");   // header for your replay
  out.flush();
}

void draw() {
  background(245);
  fill(0);
  text("WASD / Arrow keys to drive | SPACE=Stop | Baud " + BAUD, 14, 26);
  text("Writing: " + outName, 14, 48);
  text("Rows written: " + rows, 14, 70);
  text("Live ticks  L=" + lastL + "   R=" + lastR, 14, 92);
}

// --- SERIAL: parse safely and write ticks ---
void serialEvent(Serial p) {
  try {
    String line = p.readStringUntil('\n');
    if (line == null) return;
    line = line.replace("\r","").trim();
    if (line.length() == 0) return;

    // Header line? autodetect columns by name
    if (!headerParsed && (line.toLowerCase().contains("t_ms") || line.toLowerCase().contains("ticksl"))) {
      String[] cols = split(line, ',');
      mapTickColumns(cols);
      headerParsed = true;
      return;
    }

    // Expect: t_ms,ticksL,ticksR,...
    String[] parts = split(line, ',');
    if (parts.length < 3) return;            // ignore partial lines

    // First field should be numeric t_ms; skip if it's not (avoids stray headers)
    if (!parts[0].matches("\\d+")) return;

    // If header never arrived, fall back to classic indices (1:L, 2:R)
    if (idxTicksL < 0 || idxTicksR < 0) { idxTicksL = 1; idxTicksR = 2; }

    String sL = trim(parts[idxTicksL]);
    String sR = trim(parts[idxTicksR]);
    if (!sL.matches("-?\\d+") || !sR.matches("-?\\d+")) return;

    lastL = Long.parseLong(sL);
    lastR = Long.parseLong(sR);

    // Write ONLY the ticks to the CSV
    out.println(sL + "," + sR);
    out.flush();
    rows++;
  } catch (Exception e) {
    // If anything goes wrong, swallow the error so serialEvent keeps running.
    println("serialEvent error: " + e.getMessage());
  }
}

void mapTickColumns(String[] cols) {
  idxTicksL = -1; idxTicksR = -1;
  for (int i=0; i<cols.length; i++) {
    String c = cols[i].trim().toLowerCase();
    if (c.equals("ticksl")) idxTicksL = i;
    if (c.equals("ticksr")) idxTicksR = i;
  }
  // Fallback if header is odd but order is classic
  if (idxTicksL < 0) idxTicksL = min(1, cols.length-1);
  if (idxTicksR < 0) idxTicksR = min(2, cols.length-1);
}

// --- INPUT: simple command sender ---
void keyPressed() {
  if (key == 'w' || key == 'W') up = true;
  if (key == 's' || key == 'S') down = true;
  if (key == 'a' || key == 'A') leftKey = true;
  if (key == 'd' || key == 'D') rightKey = true;

  if (key == CODED) {
    if (keyCode == UP) up = true;
    if (keyCode == DOWN) down = true;
    if (keyCode == LEFT) leftKey = true;
    if (keyCode == RIGHT) rightKey = true;
  }

  if (key == ' ') { up = down = leftKey = rightKey = false; send("S"); return; }
  send(currentCmd());
}

void keyReleased() {
  if (key == 'w' || key == 'W') up = false;
  if (key == 's' || key == 'S') down = false;
  if (key == 'a' || key == 'A') leftKey = false;
  if (key == 'd' || key == 'D') rightKey = false;

  if (key == CODED) {
    if (keyCode == UP) up = false;
    if (keyCode == DOWN) down = false;
    if (keyCode == LEFT) leftKey = false;
    if (keyCode == RIGHT) rightKey = false;
  }
  send(currentCmd());
}

String currentCmd() {
  if (up && rightKey) return "FR";
  if (up && leftKey)  return "FL";
  if (down && rightKey) return "BR";
  if (down && leftKey)  return "BL";
  if (up) return "F";
  if (down) return "B";
  if (rightKey) return "R";
  if (leftKey) return "L";
  return "S";
}

void send(String cmd) {
  if (port != null) {
    try { port.write(cmd + "\n"); }
    catch (Exception e) { println("write failed: " + e.getMessage()); }
  }
}

// Save file and close port on exit
void dispose() {
  if (out != null) { out.flush(); out.close(); }
  if (port != null) { port.stop(); }
}


