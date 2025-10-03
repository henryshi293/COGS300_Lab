// Processing 4.x — Replay from ticks+cmd CSV (exact path reproduction)
// CSV format (header on first line): ticksL,ticksR,cmd

import processing.serial.Serial;

final int BAUD = 115200;
int PORT_INDEX = 3;                               // <-- set after checking Serial.list()
final String CSV_FILE = "ticks_cmd_20251002_182043.csv";  // e.g., your recorded file

// Tuning
final int   KEEP_ALIVE_MS  = 350;   // periodically resend the active command
final int   MIN_TOL_TICKS  = 3;     // completion tolerance floor (ticks)
final float TOL_FRAC       = 0.15f; // need ~85% of recorded ticks to count reached
final int   SEG_TIMEOUT_MS = 7000;  // safety timeout per segment (ms)

// Serial & live telemetry
Serial port;
long liveL = 0, liveR = 0;          // parsed from Arduino telemetry lines

// Segment data
class Segment {
  String cmd;   // "F","B","L","R","FL","FR","BL","BR","S"
  int dL, dR;   // target delta ticks (non-negative)
  Segment(String c, int dl, int dr){ cmd=c; dL=dl; dR=dr; }
  public String toString(){ return cmd+" dL="+dL+" dR="+dR; }
}
ArrayList<Segment> segs = new ArrayList<Segment>();
int segIdx = 0;

long baseL = 0, baseR = 0;   // live ticks at start of current segment
int segStartMs = 0;

String lastSent = "";
int lastSendAt = 0;

void setup() {
  size(820, 220);
  textSize(14);

  // Open serial
  println("Ports:");
  printArray(Serial.list());
  if (Serial.list().length == 0) {
    println("No serial ports found.");
    exit();
    return;
  }
  if (PORT_INDEX < 0 || PORT_INDEX >= Serial.list().length) {
    println("Set PORT_INDEX (see printed list).");
    exit();
    return;
  }
  port = new Serial(this, Serial.list()[PORT_INDEX], BAUD);
  port.bufferUntil('\n');

  // Load CSV and build segments using the recorded commands
  if (!loadSegmentsFromCSV(CSV_FILE)) {
    println("Failed to load segments from CSV. Exiting.");
    exit();
    return;
  }

  // Initialize baselines and start immediately
  baseL = liveL; baseR = liveR;
  segStartMs = millis();
  if (!segs.isEmpty()) send(segs.get(0).cmd);
}

void draw() {
  background(248);
  fill(0);
  text("Replay from: " + CSV_FILE + " | PortIdx=" + PORT_INDEX + " @ " + BAUD, 14, 24);
  text("Segments: " + segs.size() + "   Index: " + segIdx, 14, 46);
  text("Live ticks  L=" + liveL + "   R=" + liveR + "   Last sent: " + (lastSent.length()==0?"(none)":lastSent), 14, 68);

  if (segIdx < segs.size()) {
    Segment s = segs.get(segIdx);
    long dL = liveL - baseL, dR = liveR - baseR;
    text("Current target -> " + s.toString(), 14, 92);
    text("Progress -> dL=" + dL + "  dR=" + dR, 14, 114);
  } else {
    text("DONE. Sent S.", 14, 92);
    return;
  }

  // Keep-alive
  if (millis() - lastSendAt > KEEP_ALIVE_MS && lastSent.length() > 0) {
    send(lastSent);
  }

  // Step replay
  stepReplay();
}

// ---------- CSV -> segments ----------
boolean loadSegmentsFromCSV(String path) {
  String[] lines = loadStrings(path);
  if (lines == null || lines.length < 2) {
    println("CSV empty or not found: " + path);
    return false;
  }

  // Parse rows: ticksL,ticksR,cmd
  class Row { long L, R; String cmd; Row(long l,long r,String c){L=l;R=r;cmd=c;} }
  ArrayList<Row> rows = new ArrayList<Row>();

  int start = 0;
  String hdr = lines[0].trim().toLowerCase();
  if (hdr.contains("ticksl") && hdr.contains("ticksr")) start = 1;

  for (int i=start; i<lines.length; i++) {
    String line = trim(lines[i]);
    if (line.length() == 0) continue;
    String[] p = split(line, ',');
    if (p.length < 3) continue;
    String sL = trim(p[0]);
    String sR = trim(p[1]);
    String sC = trim(p[2]);
    if (!sL.matches("\\d+") || !sR.matches("\\d+")) continue;
    if (sC.length() == 0) sC = "S";
    long vl = Long.parseLong(sL);
    long vr = Long.parseLong(sR);
    rows.add(new Row(vl, vr, sC));
  }

  if (rows.size() < 2) {
    println("Not enough usable rows.");
    return false;
  }

  // Group consecutive rows by recorded cmd and compute target deltas
  segs.clear();
  int i0 = 0;
  while (i0 < rows.size()-1) {
    String c = rows.get(i0).cmd;
    int i1 = i0 + 1;
    while (i1 < rows.size() && rows.get(i1).cmd.equals(c)) i1++;

    // Range [i0 .. i1-1] is a contiguous stretch of the same command
    if (!c.equals("S")) {
      Row startRow = rows.get(i0);
      Row endRow   = rows.get(i1-1);
      int dL = (int) max(0, endRow.L - startRow.L);
      int dR = (int) max(0, endRow.R - startRow.R);
      if (dL >= 1 || dR >= 1) {
        segs.add(new Segment(c, dL, dR));
      }
    }
    i0 = i1;
  }

  println("Built " + segs.size() + " segments from " + rows.size() + " rows.");
  return segs.size() > 0;
}

// ---------- Replay logic ----------
void stepReplay() {
  if (segIdx >= segs.size()) {
    send("S");
    return;
  }
  Segment s = segs.get(segIdx);

  long dLnow = liveL - baseL;
  long dRnow = liveR - baseR;

  int tolL = max(MIN_TOL_TICKS, (int)(s.dL * (1.0f - TOL_FRAC)));
  int tolR = max(MIN_TOL_TICKS, (int)(s.dR * (1.0f - TOL_FRAC)));
  boolean gotL = (s.dL == 0) ? true : (dLnow >= tolL);
  boolean gotR = (s.dR == 0) ? true : (dRnow >= tolR);

  boolean timedOut = (millis() - segStartMs) > SEG_TIMEOUT_MS;

  if ((gotL && gotR) || timedOut) {
    // Move to next segment
    segIdx++;
    baseL = liveL; baseR = liveR;
    segStartMs = millis();
    if (segIdx < segs.size()) {
      send(segs.get(segIdx).cmd);
    } else {
      send("S");
    }
  } else {
    // Ensure the intended command is being held
    if (!s.cmd.equals(lastSent)) send(s.cmd);
  }
}

// ---------- Serial I/O ----------
void serialEvent(Serial p) {
  try {
    String line = p.readStringUntil('\n');
    if (line == null) return;
    line = line.replace("\r","").trim();
    if (line.length() == 0) return;

    // Expect Arduino telemetry like:
    // t_ms,ticksL,ticksR,spdL_mm_s,spdR_mm_s,cmd,pwmL,pwmR
    String[] a = split(line, ',');
    if (a.length < 3 || !a[0].matches("\\d+")) return;

    liveL = Long.parseLong(a[1].trim());
    liveR = Long.parseLong(a[2].trim());
  } catch (Exception e) {
    // keep going
  }
}

void send(String c) {
  try {
    port.write(c + "\n");
    lastSent = c;
    lastSendAt = millis();
    println("SEND: " + c);
  } catch (Exception e) {
    println("write fail: " + e.getMessage());
  }
}

void dispose() {
  try { send("S"); } catch(Exception e){}
  try { if (port != null) port.stop(); } catch(Exception e){}
}
