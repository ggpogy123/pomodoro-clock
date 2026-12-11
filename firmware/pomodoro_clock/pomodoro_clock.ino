/*
 * Desk Pomodoro Clock & Live NTP Clock
 * Target: 30-pin DOIT ESP32 DevKit V1 + 16x2 I2C LCD (0x27)
 *
 * Pinout (matches hardware/pomodoro-clk.kicad_pcb):
 *   - LCD SDA      : GPIO 21 (J1 Pin 5 -> J3 Pin 3)
 *   - LCD SCL      : GPIO 22 (J1 Pin 2 -> J3 Pin 4)
 *   - SW1 Start    : GPIO 25 (J2 Pin 8, INPUT_PULLUP, active LOW)
 *   - SW2 Skip/Mode: GPIO 26 (J2 Pin 9, INPUT_PULLUP, active LOW)
 *   - SW3 Reset    : GPIO 27 (J2 Pin 10, INPUT_PULLUP, active LOW)
 *   - BZ1 Buzzer   : GPIO 33 (J2 Pin 7, 5V passive piezo buzzer)
 *
 * Libraries required in Arduino IDE:
 *   - LiquidCrystal I2C (by Frank de Brabander)
 *   - ESP32 board package (by Espressif Systems)
 *
 * Note: Written with AI assistance; not yet tested on physical hardware.
 */

#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>

// ---------------- Wi-Fi & NTP Settings ----------------
const char* WIFI_SSID     = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* NTP_SERVER    = "pool.ntp.org";
const long  GMT_OFFSET_SEC = 19800; // IST (UTC +5:30)
const int   DAYLIGHT_OFFSET_SEC = 0;

// ---------------- Pin Definitions ----------------
constexpr uint8_t PIN_BTN_START = 25; // SW1: Start / Pause
constexpr uint8_t PIN_BTN_SKIP  = 26; // SW2: Short = Skip phase, Long = Toggle Clock mode
constexpr uint8_t PIN_BTN_RESET = 27; // SW3: Reset current timer
constexpr uint8_t PIN_BUZZER    = 33; // BZ1: Passive piezo buzzer

// ---------------- Timer Durations (seconds) ----------------
constexpr unsigned long FOCUS_DURATION_SEC      = 25UL * 60UL;
constexpr unsigned long SHORT_BREAK_SEC         = 5UL  * 60UL;
constexpr unsigned long LONG_BREAK_SEC          = 15UL * 60UL;
constexpr uint8_t       SESSIONS_BEFORE_LONG    = 4;

// ---------------- LCD Setup ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Custom 5x8 progress bar characters (0 to 5 filled columns)
byte BAR_CHARS[6][8] = {
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
  {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10},
  {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18},
  {0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C, 0x1C},
  {0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E, 0x1E},
  {0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F}
};

// ---------------- App State ----------------
enum DisplayMode { MODE_POMODORO, MODE_CLOCK };
enum PomoPhase   { PHASE_FOCUS, PHASE_SHORT_BREAK, PHASE_LONG_BREAK };

DisplayMode currentMode = MODE_POMODORO;
PomoPhase   currentPhase = PHASE_FOCUS;

bool isRunning = false;
bool wifiConnected = false;
uint8_t completedFocusCount = 0;

unsigned long totalPhaseSec = FOCUS_DURATION_SEC;
unsigned long remainingSec  = FOCUS_DURATION_SEC;
unsigned long lastTickMs    = 0;
unsigned long lastClockDrawMs = 0;

// ---------------- Button Debounce State ----------------
struct ButtonState {
  uint8_t pin;
  bool lastRaw;
  bool stableState;
  unsigned long lastDebounceMs;
  unsigned long pressedAtMs;
  bool longPressHandled;
};

ButtonState btnStart = {PIN_BTN_START, HIGH, HIGH, 0, 0, false};
ButtonState btnSkip  = {PIN_BTN_SKIP,  HIGH, HIGH, 0, 0, false};
ButtonState btnReset = {PIN_BTN_RESET, HIGH, HIGH, 0, 0, false};

constexpr unsigned long DEBOUNCE_MS   = 50;
constexpr unsigned long LONG_PRESS_MS = 800;

// ---------------- Buzzer Helpers ----------------
void beepClick() {
  tone(PIN_BUZZER, 1200, 35);
}

void playFocusDoneMelody() {
  const int notes[] = {523, 659, 784, 1047}; // C5 E5 G5 C6
  const int durs[]  = {120, 120, 120, 260};
  for (int i = 0; i < 4; i++) {
    tone(PIN_BUZZER, notes[i], durs[i]);
    delay(durs[i] + 40);
  }
  noTone(PIN_BUZZER);
}

void playBreakDoneMelody() {
  const int notes[] = {784, 659, 784}; // G5 E5 G5
  const int durs[]  = {140, 140, 240};
  for (int i = 0; i < 3; i++) {
    tone(PIN_BUZZER, notes[i], durs[i]);
    delay(durs[i] + 40);
  }
  noTone(PIN_BUZZER);
}

// ---------------- Pomodoro Helpers ----------------
const char* getPhaseLabel(PomoPhase phase) {
  switch (phase) {
    case PHASE_FOCUS:       return "FOCUS";
    case PHASE_SHORT_BREAK: return "BREAK";
    case PHASE_LONG_BREAK:  return "L-BRK";
  }
  return "FOCUS";
}

unsigned long getPhaseDuration(PomoPhase phase) {
  switch (phase) {
    case PHASE_FOCUS:       return FOCUS_DURATION_SEC;
    case PHASE_SHORT_BREAK: return SHORT_BREAK_SEC;
    case PHASE_LONG_BREAK:  return LONG_BREAK_SEC;
  }
  return FOCUS_DURATION_SEC;
}

void setPhase(PomoPhase nextPhase, bool autoStart) {
  currentPhase  = nextPhase;
  totalPhaseSec = getPhaseDuration(nextPhase);
  remainingSec  = totalPhaseSec;
  isRunning     = autoStart;
  lastTickMs    = millis();
}

void advancePhase(bool playSound) {
  if (currentPhase == PHASE_FOCUS) {
    completedFocusCount++;
    if (playSound) playFocusDoneMelody();
    if (completedFocusCount % SESSIONS_BEFORE_LONG == 0) {
      setPhase(PHASE_LONG_BREAK, false);
    } else {
      setPhase(PHASE_SHORT_BREAK, false);
    }
  } else {
    if (playSound) playBreakDoneMelody();
    setPhase(PHASE_FOCUS, false);
  }
}

// ---------------- LCD Drawing ----------------
void drawProgressBar(unsigned long elapsed, unsigned long total) {
  lcd.setCursor(0, 1);
  if (total == 0) total = 1;
  uint8_t totalPixels = 16 * 5; // 80 pixel columns across 16 chars
  uint8_t filledPixels = (uint8_t)((elapsed * totalPixels) / total);

  for (uint8_t col = 0; col < 16; col++) {
    int rem = (int)filledPixels - (int)(col * 5);
    if (rem <= 0) {
      lcd.write((uint8_t)0);
    } else if (rem >= 5) {
      lcd.write((uint8_t)5);
    } else {
      lcd.write((uint8_t)rem);
    }
  }
}

void drawPomodoroScreen() {
  char line0[17];
  unsigned long mins = remainingSec / 60;
  unsigned long secs = remainingSec % 60;
  const char* statusTag = isRunning ? "RUN" : "PSD";

  snprintf(line0, sizeof(line0), "%-5s %s  %02lu:%02lu",
           getPhaseLabel(currentPhase), statusTag, mins, secs);

  lcd.setCursor(0, 0);
  lcd.print(line0);
  drawProgressBar(totalPhaseSec - remainingSec, totalPhaseSec);
}

void drawClockScreen() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 100)) {
    lcd.setCursor(0, 0);
    lcd.print("WiFi / NTP Sync ");
    lcd.setCursor(0, 1);
    lcd.print(wifiConnected ? "Waiting for time" : "Offline Mode    ");
    return;
  }

  char line0[17];
  char line1[17];
  strftime(line0, sizeof(line0), "  %I:%M:%S %p   ", &timeinfo);
  strftime(line1, sizeof(line1), " %a, %d %b %Y", &timeinfo);

  lcd.setCursor(0, 0);
  lcd.print(line0);
  lcd.setCursor(0, 1);
  lcd.print(line1);
}

// ---------------- Button Polling ----------------
// Returns: 0 = no event, 1 = short press, 2 = long press
uint8_t pollButton(ButtonState& btn, bool allowLongPress) {
  bool raw = digitalRead(btn.pin);
  unsigned long now = millis();

  if (raw != btn.lastRaw) {
    btn.lastDebounceMs = now;
    btn.lastRaw = raw;
  }

  if ((now - btn.lastDebounceMs) > DEBOUNCE_MS) {
    if (raw != btn.stableState) {
      btn.stableState = raw;
      if (btn.stableState == LOW) {
        btn.pressedAtMs = now;
        btn.longPressHandled = false;
      } else {
        if (!btn.longPressHandled) {
          return 1; // short press on release
        }
      }
    } else if (allowLongPress && btn.stableState == LOW && !btn.longPressHandled) {
      if ((now - btn.pressedAtMs) >= LONG_PRESS_MS) {
        btn.longPressHandled = true;
        return 2; // long press triggered
      }
    }
  }
  return 0;
}

// ---------------- Wi-Fi & Setup ----------------
void connectWiFi() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi ");
  lcd.setCursor(0, 1);
  lcd.print("Please wait...  ");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < 8000) {
    delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    lcd.setCursor(0, 1);
    lcd.print("WiFi Connected! ");
    delay(700);
  } else {
    wifiConnected = false;
    lcd.setCursor(0, 1);
    lcd.print("Offline Pomo OK ");
    delay(700);
  }
  lcd.clear();
}

void setup() {
  pinMode(PIN_BTN_START, INPUT_PULLUP);
  pinMode(PIN_BTN_SKIP,  INPUT_PULLUP);
  pinMode(PIN_BTN_RESET, INPUT_PULLUP);
  pinMode(PIN_BUZZER,    OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin();
  lcd.init();
  lcd.backlight();

  for (uint8_t i = 0; i < 6; i++) {
    lcd.createChar(i, BAR_CHARS[i]);
  }

  connectWiFi();
  setPhase(PHASE_FOCUS, false);
  drawPomodoroScreen();
}

void loop() {
  unsigned long now = millis();

  // SW1: Start / Pause (or switch back to Pomodoro if in Clock mode)
  if (pollButton(btnStart, false) == 1) {
    beepClick();
    if (currentMode == MODE_CLOCK) {
      currentMode = MODE_POMODORO;
      lcd.clear();
    } else {
      isRunning = !isRunning;
      lastTickMs = now;
    }
    drawPomodoroScreen();
  }

  // SW2: Short press = Skip phase, Long press = Toggle Pomodoro / Live Clock
  uint8_t skipEvt = pollButton(btnSkip, true);
  if (skipEvt == 1 && currentMode == MODE_POMODORO) {
    beepClick();
    advancePhase(false);
    drawPomodoroScreen();
  } else if (skipEvt == 2) {
    beepClick();
    currentMode = (currentMode == MODE_POMODORO) ? MODE_CLOCK : MODE_POMODORO;
    lcd.clear();
    if (currentMode == MODE_POMODORO) {
      drawPomodoroScreen();
    } else {
      drawClockScreen();
    }
  }

  // SW3: Reset current timer
  if (pollButton(btnReset, false) == 1 && currentMode == MODE_POMODORO) {
    beepClick();
    setPhase(currentPhase, false);
    drawPomodoroScreen();
  }

  // Timer tick (runs even while viewing Live Clock)
  if (isRunning && (now - lastTickMs) >= 1000) {
    lastTickMs += 1000;
    if (remainingSec > 0) {
      remainingSec--;
      if (currentMode == MODE_POMODORO) {
        drawPomodoroScreen();
      }
    }
    if (remainingSec == 0) {
      currentMode = MODE_POMODORO;
      lcd.clear();
      advancePhase(true);
      drawPomodoroScreen();
    }
  }

  // Refresh live clock every 500 ms
  if (currentMode == MODE_CLOCK && (now - lastClockDrawMs) >= 500) {
    lastClockDrawMs = now;
    drawClockScreen();
  }
}
