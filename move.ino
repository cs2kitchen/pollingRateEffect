/*
  CS2 Kitchen Teensy Mouse / ADAD Test

  Arduino IDE:
    USB Type: Serial + Keyboard + Mouse + Joystick

  Auto behavior:
    - Starts automatically after 15 seconds
    - Default mode is BOTH mouse + keyboard ADAD
    - Change selectDefaultMode() to switch mode easily

  Modes:
    MOUSE = mouse movement only
    ADAD  = keyboard A/D movement only
    MIXED = mouse movement + ADAD

  CapframeX:
    make sure to bind f4 to capframex record

  HZ Guide:
  Make sure to change descriptor values and mouse_interval values to change your HZ for teensy
  Also compile, disconnect and reupload everytime you change descriptor values 
*/

#include <Arduino.h>
#include <Keyboard.h>
#include <Mouse.h>

enum TestMode {
  MODE_MOUSE,
  MODE_ADAD,
  MODE_MIXED
};

enum RunState {
  STATE_IDLE,
  STATE_DELAYING,
  STATE_RUNNING
};

RunState state = STATE_IDLE;


// Keep ONLY one return active.
// Comment/uncomment these lines to change test type.

TestMode selectDefaultMode() {
  // return MODE_MOUSE;  // Mouse only
  // return MODE_ADAD;   // Keyboard only: A/D ADAD
  return MODE_MIXED;     // Both mouse + keyboard
}

const bool AUTO_START_ON_BOOT = true;
const uint32_t AUTO_START_DELAY_MS = 15000; // 15 seconds

TestMode mode = MODE_MIXED;

uint32_t targetRateHz = 8000;
uint32_t reportIntervalUs = 125;
uint32_t durationMs = 30000;
uint32_t startDelayMs = AUTO_START_DELAY_MS;
uint32_t adadHoldMs = 250;

// don't go over 127 for larhger swipes keep at default and change in game sens
int mouseIntensity = 80;
bool useF4Markers = true;

// If START_CONSOLE_COMMAND is empty, console command is skipped automatically.
const bool USE_START_CONSOLE_COMMAND = true;

const char CONSOLE_KEY = '`';

const char START_CONSOLE_COMMAND[] =
  "";

uint32_t delayStartMs = 0;
uint32_t runStartMs = 0;
uint32_t lastReportUs = 0;
uint32_t lastAdadMs = 0;

uint32_t mouseStep = 0;
uint32_t adadStep = 0;
uint32_t mouseReportCount = 0;
uint32_t adadSwitchCount = 0;

String upperString(String s) {
  s.trim();
  s.toUpperCase();
  return s;
}

String getTokenValue(const String &line, const String &key, const String &fallback) {
  int keyIndex = line.indexOf(key + "=");
  if (keyIndex < 0) return fallback;

  int valueStart = keyIndex + key.length() + 1;
  int valueEnd = line.indexOf(' ', valueStart);

  if (valueEnd < 0) valueEnd = line.length();

  return line.substring(valueStart, valueEnd);
}

uint32_t getUintValue(const String &line, const String &key, uint32_t fallback) {
  String value = getTokenValue(line, key, "");

  if (value.length() == 0) return fallback;

  long parsed = value.toInt();

  if (parsed < 0) return fallback;

  return (uint32_t)parsed;
}

const char *modeToText(TestMode m) {
  if (m == MODE_MOUSE) return "MOUSE";
  if (m == MODE_ADAD) return "ADAD";
  return "MIXED";
}

void tapConsoleKey() {
  Keyboard.write(CONSOLE_KEY);
  delay(250);
}

void pressEnter() {
  Keyboard.press(KEY_ENTER);
  delay(35);
  Keyboard.release(KEY_ENTER);
  delay(150);
}

void runStartConsoleCommand() {
  if (!USE_START_CONSOLE_COMMAND) return;

  // Do not open console if no command is set.
  if (START_CONSOLE_COMMAND[0] == '\0') return;

  tapConsoleKey();

  delay(2000);

  Keyboard.print(START_CONSOLE_COMMAND);

  delay(1000);

  pressEnter();

  delay(2000);

  tapConsoleKey();

  delay(2000);
}

// in capframex bind f4 to record and make sure your time is set to 0
void tapF4() {
  if (!useF4Markers) return;

  Keyboard.press(KEY_F4);
  delay(35);
  Keyboard.release(KEY_F4);
  delay(35);
}

void releaseMovementKeys() {
  Keyboard.release('w');
  Keyboard.release('a');
  Keyboard.release('s');
  Keyboard.release('d');
}

void pressOnlyA() {
  Keyboard.release('d');
  Keyboard.release('w');
  Keyboard.release('s');
  Keyboard.press('a');
}

void pressOnlyD() {
  Keyboard.release('a');
  Keyboard.release('w');
  Keyboard.release('s');
  Keyboard.press('d');
}

void resetPatternState() {
  mouseStep = 0;
  adadStep = 0;
  mouseReportCount = 0;
  adadSwitchCount = 0;
}

void runAdadPattern() {
  uint32_t nowMs = millis();

  if ((uint32_t)(nowMs - lastAdadMs) < adadHoldMs) {
    return;
  }

  lastAdadMs += adadHoldMs;

  if ((uint32_t)(nowMs - lastAdadMs) > adadHoldMs * 4UL) {
    lastAdadMs = nowMs;
  }

  if ((adadStep & 1) == 0) {
    pressOnlyA();
  } else {
    pressOnlyD();
  }

  adadStep++;
  adadSwitchCount++;
}

void runMousePattern() {
  int i = constrain(mouseIntensity, 1, 127);

  int dx = 0;
  int dy = 0;

  switch (mouseStep & 7) {
    case 0:
      dx = i;
      dy = i;
      break;

    case 1:
      dx = -i;
      dy = i;
      break;

    case 2:
      dx = i;
      dy = -i;
      break;

    case 3:
      dx = -i;
      dy = -i;
      break;

    case 4:
      dx = i;
      dy = 0;
      break;

    case 5:
      dx = -i;
      dy = 0;
      break;

    case 6:
      dx = 0;
      dy = i;
      break;

    case 7:
      dx = 0;
      dy = -i;
      break;
  }

  Mouse.move(dx, dy, 0);

  mouseStep++;
  mouseReportCount++;
}

void finishTest(const char *reason) {
  releaseMovementKeys();

  tapF4();

  state = STATE_IDLE;
  digitalWriteFast(LED_BUILTIN, LOW);

  Serial.print("DONE reason=");
  Serial.print(reason);

  Serial.print(" mode=");
  Serial.print(modeToText(mode));

  Serial.print(" mouse_reports=");
  Serial.print(mouseReportCount);

  Serial.print(" adad_switches=");
  Serial.print(adadSwitchCount);

  Serial.print(" elapsed_ms=");
  Serial.println((uint32_t)(millis() - runStartMs));
}

void beginRunning() {
  resetPatternState();
  releaseMovementKeys();

  runStartConsoleCommand();

  tapF4();

  runStartMs = millis();
  lastReportUs = micros();
  lastAdadMs = millis();

  state = STATE_RUNNING;

  if (mode == MODE_ADAD || mode == MODE_MIXED) {
    pressOnlyA();
    adadStep = 1;
    adadSwitchCount = 1;
  }

  Serial.print("RUNNING mode=");
  Serial.print(modeToText(mode));

  Serial.print(" rate=");
  Serial.print(targetRateHz);

  Serial.print(" duration_ms=");
  Serial.print(durationMs);

  Serial.print(" delay_ms=");
  Serial.print(startDelayMs);

  Serial.print(" f4=");
  Serial.println(useF4Markers ? 1 : 0);
}

void armAutoStart() {
  mode = selectDefaultMode();

  reportIntervalUs = max((uint32_t)1, (uint32_t)(1000000UL / targetRateHz));

  startDelayMs = AUTO_START_DELAY_MS;
  delayStartMs = millis();

  releaseMovementKeys();

  state = STATE_DELAYING;

  Serial.print("AUTO_ARMED mode=");
  Serial.print(modeToText(mode));

  Serial.print(" delay_ms=");
  Serial.print(startDelayMs);

  Serial.print(" rate=");
  Serial.println(targetRateHz);
}

void startFromCommand(String line) {
  line = upperString(line);

  String modeName = getTokenValue(line, "MODE", "MIXED");

  if (modeName == "MOUSE") {
    mode = MODE_MOUSE;
  } else if (modeName == "ADAD") {
    mode = MODE_ADAD;
  } else if (modeName == "MIXED") {
    mode = MODE_MIXED;
  } else {
    mode = selectDefaultMode();
  }

  targetRateHz = getUintValue(line, "RATE", 8000);
  targetRateHz = constrain(targetRateHz, 125, 8000);

  reportIntervalUs = max((uint32_t)1, (uint32_t)(1000000UL / targetRateHz));

  durationMs = getUintValue(line, "DURATION", 30000);
  durationMs = constrain(durationMs, 1000, 120000);

  startDelayMs = getUintValue(line, "DELAY", AUTO_START_DELAY_MS);
  startDelayMs = constrain(startDelayMs, 0, 60000);

  adadHoldMs = getUintValue(line, "ADAD", 250);
  adadHoldMs = constrain(adadHoldMs, 10, 5000);

  mouseIntensity = (int)getUintValue(line, "INTENSITY", 80);
  mouseIntensity = constrain(mouseIntensity, 1, 127);

  useF4Markers = getUintValue(line, "F4", 1) != 0;

  releaseMovementKeys();

  if (startDelayMs == 0) {
    beginRunning();
  } else {
    delayStartMs = millis();
    state = STATE_DELAYING;

    Serial.print("ARMED mode=");
    Serial.print(modeToText(mode));

    Serial.print(" delay_ms=");
    Serial.print(startDelayMs);

    Serial.print(" rate=");
    Serial.println(targetRateHz);
  }
}

void handleSerialLine(String line) {
  line.trim();

  if (line.length() == 0) return;

  String cmd = upperString(line);

  if (cmd.startsWith("START")) {
    if (state != STATE_IDLE) {
      Serial.println("ERR busy");
      return;
    }

    startFromCommand(line);
    return;
  }

  if (cmd.startsWith("STOP")) {
    if (state == STATE_RUNNING) {
      finishTest("STOP");
    } else {
      releaseMovementKeys();
      state = STATE_IDLE;
      digitalWriteFast(LED_BUILTIN, LOW);
      Serial.println("STOPPED");
    }

    return;
  }

  if (cmd.startsWith("PING")) {
    Serial.println("PONG");
    return;
  }

  if (cmd.startsWith("RELEASE")) {
    releaseMovementKeys();
    Serial.println("RELEASED");
    return;
  }

  Serial.println("ERR unknown_command");
}

void pollSerial() {
  static String line = "";

  while (Serial.available() > 0) {
    char c = (char)Serial.read();

    if (c == '\n' || c == '\r') {
      if (line.length() > 0) {
        handleSerialLine(line);
        line = "";
      }
    } else {
      line += c;

      if (line.length() > 220) {
        line = "";
      }
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);

  Serial.begin(115200);
  Keyboard.begin();
  Mouse.begin();

  releaseMovementKeys();

  delay(800);

  Serial.println("READY cs2kitchen_mouse_adad_controller");

  if (AUTO_START_ON_BOOT) {
    armAutoStart();
  }
}

void loop() {
  pollSerial();

  if (state == STATE_IDLE) {
    digitalWriteFast(LED_BUILTIN, LOW);
    return;
  }

  if (state == STATE_DELAYING) {
    digitalWriteFast(LED_BUILTIN, (millis() / 250) & 1);

    if ((uint32_t)(millis() - delayStartMs) >= startDelayMs) {
      beginRunning();
    }

    return;
  }

  digitalWriteFast(LED_BUILTIN, HIGH);

  if ((uint32_t)(millis() - runStartMs) >= durationMs) {
    finishTest("TIME");
    return;
  }

  uint32_t nowUs = micros();

  if ((uint32_t)(nowUs - lastReportUs) >= reportIntervalUs) {
    lastReportUs += reportIntervalUs;

    if ((uint32_t)(nowUs - lastReportUs) > reportIntervalUs * 8UL) {
      lastReportUs = nowUs;
    }

    if (mode == MODE_MOUSE || mode == MODE_MIXED) {
      runMousePattern();
    }

    if (mode == MODE_ADAD || mode == MODE_MIXED) {
      runAdadPattern();
    }
  }
}
