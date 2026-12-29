// =============================================================================
//  VerhoBot V2 firmware  -  ESP32-C3 SuperMini curtain robot
//  https://github.com/migit/verhoBot
//
//  Features
//   - Encoder position control (quadrature, GPIO6/7) with auto-calibration, stall
//     detection and a time-based fallback when no encoder is fitted
//   - Soft start / soft stop PWM, adjustable speed, reversible direction
//   - Deep-sleep scheduler (8 slots, weekday masks, local time with DST, NTP resync)
//   - Wake button on GPIO1: toggles the curtain, then opens the dashboard
//   - Battery voltage / percentage, charger status (STAT pin), low-battery lockout
//   - Dashboard (dark HUD theme), JSON API, OTA updates, mDNS (verhobot.local)
//   - Captive-portal WiFi provisioning (no hard-coded credentials)
// =============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <time.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "pins.h"
#include "web_ui.h"

#ifndef FW_VERSION
#define FW_VERSION "2.0.0"
#endif

// ---- PWM abstraction (Arduino-ESP32 core 2.x and 3.x) -------------------------
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define PWM_ATTACH()  ledcAttach(PWMA, PWM_FREQ, PWM_RESOLUTION_BITS)
  #define PWM_WRITE(d)  ledcWrite(PWMA, (d))
#else
  #define PWM_ATTACH()  do { ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION_BITS); ledcAttachPin(PWMA, PWM_CHANNEL); } while (0)
  #define PWM_WRITE(d)  ledcWrite(PWM_CHANNEL, (d))
#endif

// ---- RTC memory (survives deep sleep) ------------------------------------------
RTC_DATA_ATTR uint32_t rtcBootCount = 0;
RTC_DATA_ATTR time_t   rtcLastSync  = 0;   // last successful NTP sync
RTC_DATA_ATTR time_t   rtcLastEvent = 0;   // epoch of the last schedule event that ran

// ---- Settings (NVS) -----------------------------------------------------------------
struct SchedEntry { bool en; uint8_t h, m, days, pct; };
struct Settings {
  String   ssid, pass;
  bool     invert;
  uint8_t  speed;       // percent
  uint8_t  windowSec;   // awake time after a button wake
  bool     encMode;     // true = position from encoder counts, false = time based
  int8_t   encSign;     // +1 / -1: encoder direction relative to OPEN
  int32_t  total;       // full travel (encoder counts or ms)
  int32_t  pos;         // last saved position (0 = closed, total = open)
  SchedEntry sched[MAX_SCHED];
} S;

// ---- Globals ------------------------------------------------------------------------
Preferences prefs;
WebServer   server(80);
DNSServer   dns;

enum State : uint8_t { ST_IDLE, ST_OPENING, ST_CLOSING, ST_CALIB };
enum Dir   : int8_t  { DIR_CLOSE = -1, DIR_STOP = 0, DIR_OPEN = 1 };
enum MoveResult : uint8_t { MR_OK, MR_STOP, MR_STALL, MR_TIMEOUT, MR_BATT, MR_NOENC };

volatile State gState = ST_IDLE;
volatile bool  g_stop = false;
bool     apMode = false, staUp = false, serverUp = false, otaActive = false;
bool     stayAwake = false, calibActive = false, motorBusy = false;
uint32_t stayUntil = 0, lastActivity = 0, windowMs = 60000, restartAt = 0;
String   lastErr;
float    vbat = 0.0f;
bool     charging = false;
const char* wakeName = "power-on";
uint8_t  curDuty = 0;

// position model
int32_t posBase = 0, encBase = 0, posVirt = 0;
bool    encSeen = false;
String   deviceKey;   // per-device password: setup Wi-Fi, web login, OTA

// ---- Encoder (x4 quadrature decoder) --------------------------------------------------
#include "led.h"

static volatile int32_t g_enc  = 0;
static volatile uint8_t g_prev = 0;
static const int8_t QDEC[16] = {0, 1, -1, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 1, 0};
void IRAM_ATTR encISR() {
  uint8_t s = (uint8_t)((gpio_get_level((gpio_num_t)ENC_A_PIN) << 1) | gpio_get_level((gpio_num_t)ENC_B_PIN));
  g_enc += QDEC[((g_prev << 2) | s) & 0x0F];
  g_prev = s;
}

// =============================================================================
//  Helpers
// =============================================================================
static String jsonEsc(const String& s) {
  String o; o.reserve(s.length() + 4);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}
static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : (v > hi ? hi : v); }
static bool timeValid() { return time(nullptr) > 1735689600; }   // after 2025-01-01
static void tzInit() { setenv("TZ", TIMEZONE_STRING, 1); tzset(); }

// =============================================================================
//  Settings
// =============================================================================
static uint32_t packSched(const SchedEntry& e) {
  return (e.en ? 1u : 0u) | ((uint32_t)e.h << 1) | ((uint32_t)e.m << 6) | ((uint32_t)e.days << 12) | ((uint32_t)e.pct << 19);
}
static SchedEntry unpackSched(uint32_t v) {
  SchedEntry e;
  e.en = v & 1; e.h = (v >> 1) & 0x1F; e.m = (v >> 6) & 0x3F; e.days = (v >> 12) & 0x7F; e.pct = (v >> 19) & 0x7F;
  if (e.h > 23) e.h = 0;
  if (e.m > 59) e.m = 0;
  if (e.pct > 100) e.pct = 100;
  return e;
}
static void loadSettings() {
  prefs.begin("vb2", true);
  S.ssid      = prefs.getString("ssid", "");
  S.pass      = prefs.getString("pass", "");
  S.invert    = prefs.getBool("inv", false);
  S.speed     = (uint8_t)clampi(prefs.getUChar("spd", DEFAULT_SPEED_PCT), 30, 100);
  S.windowSec = (uint8_t)clampi(prefs.getUChar("win", DEFAULT_WEB_WINDOW_SEC), 20, 255);
  S.encMode   = prefs.getBool("encm", false);
  S.encSign   = prefs.getChar("encs", 1) < 0 ? -1 : 1;
  S.total     = prefs.getInt("tot", CURTAIN_TRAVEL_TIME);
  S.pos       = prefs.getInt("pos", 0);
  SchedEntry def = {false, 7, 0, 0x7F, 100};
  for (int i = 0; i < MAX_SCHED; i++) {
    char key[6]; snprintf(key, sizeof(key), "s%d", i);
    S.sched[i] = unpackSched(prefs.getUInt(key, packSched(def)));
  }
  prefs.end();
  if (S.total < 1) S.total = CURTAIN_TRAVEL_TIME;
  S.pos = clampi(S.pos, 0, S.total);
}
static void saveSettings() {
  prefs.begin("vb2", false);
  prefs.putString("ssid", S.ssid);
  prefs.putString("pass", S.pass);
  prefs.putBool("inv", S.invert);
  prefs.putUChar("spd", S.speed);
  prefs.putUChar("win", S.windowSec);
  prefs.putBool("encm", S.encMode);
  prefs.putChar("encs", S.encSign);
  prefs.putInt("tot", S.total);
  prefs.putInt("pos", S.pos);
  for (int i = 0; i < MAX_SCHED; i++) {
    char key[6]; snprintf(key, sizeof(key), "s%d", i);
    prefs.putUInt(key, packSched(S.sched[i]));
  }
  prefs.end();
}
static void loadKey() {
  prefs.begin("vb2", false);
  deviceKey = prefs.getString("key", "");
  if (deviceKey.length() < 10) {
    WiFi.mode(WIFI_STA);                       // radio on = true hardware randomness
    static const char abc[] = "abcdefghjkmnpqrstuvwxyz23456789";
    deviceKey = "";
    for (int i = 0; i < 10; i++) deviceKey += abc[esp_random() % (sizeof(abc) - 1)];
    prefs.putString("key", deviceKey);
    WiFi.mode(WIFI_OFF);
  }
  prefs.end();
}
static int32_t posNow();
static void savePos() {
  S.pos = clampi(posNow(), 0, S.total);
  prefs.begin("vb2", false); prefs.putInt("pos", S.pos); prefs.end();
}

// =============================================================================
//  Battery and charger
// =============================================================================
static float readBattery() {
  uint32_t sum = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) { sum += analogReadMilliVolts(BATTERY_ADC); delayMicroseconds(300); }
  return ((float)sum / ADC_SAMPLES) / 1000.0f * BATTERY_CAL;
}
static bool readCharging() { return digitalRead(CHRG_STAT_PIN) == LOW; }
static int batteryPercent(float v) {
  static const float tv[] = {4.20f, 4.15f, 4.11f, 4.08f, 4.02f, 3.98f, 3.95f, 3.91f, 3.87f, 3.85f, 3.84f, 3.82f, 3.80f, 3.79f, 3.77f, 3.75f, 3.73f, 3.71f, 3.69f, 3.61f, 3.27f};
  static const int   tp[] = {100, 95, 90, 85, 80, 75, 70, 65, 60, 55, 50, 45, 40, 35, 30, 25, 20, 15, 10, 5, 0};
  const int n = sizeof(tv) / sizeof(tv[0]);
  if (v >= tv[0]) return 100;
  if (v <= tv[n - 1]) return 0;
  for (int i = 0; i < n - 1; i++) {
    if (v <= tv[i] && v > tv[i + 1]) {
      float f = (v - tv[i + 1]) / (tv[i] - tv[i + 1]);
      return (int)(tp[i + 1] + f * (tp[i] - tp[i + 1]) + 0.5f);
    }
  }
  return 0;
}

// =============================================================================
//  Position model
// =============================================================================
static int32_t posNow() {
  if (S.encMode) return posBase + (int32_t)S.encSign * (int32_t)(g_enc - encBase);
  return posVirt;
}
static void setPos(int32_t p) {
  if (S.encMode) { posBase = p; encBase = g_enc; } else { posVirt = p; }
}
static int pctNow() {
  if (S.total <= 0) return 0;
  int32_t p = clampi(posNow(), 0, S.total);
  return (int)((int64_t)p * 100 / S.total);
}

// =============================================================================
//  Background servicing (called from long loops so STOP / status still work)
// =============================================================================
static void pump() {
  if (serverUp) {
    if (apMode) dns.processNextRequest();
    server.handleClient();
  }
  if (staUp) ArduinoOTA.handle();
  yield();
}

// =============================================================================
//  Motor
// =============================================================================
static uint8_t dutyFromPct(int pct) { return (uint8_t)((pct * PWM_MAX_DUTY) / 100); }
static void pwmWrite(uint8_t d) { curDuty = d; PWM_WRITE(d); }
static void motorDrive(Dir d) {
  // idle level: AIN1 high (GPIO2 strapping pin must be high at reset), AIN2 low
  bool fwd = (d == DIR_OPEN) != S.invert;
  digitalWrite(AIN1, fwd ? HIGH : LOW);
  digitalWrite(AIN2, fwd ? LOW : HIGH);
}
static void stopMotor() {
  pwmWrite(0);
  digitalWrite(AIN2, LOW);
  digitalWrite(AIN1, HIGH);
  digitalWrite(STBY, LOW);
  gState = ST_IDLE;
}
static void softStop() {
  for (int d = curDuty; d > MOTOR_MIN_DUTY; d -= 10) { pwmWrite((uint8_t)d); delay(12); pump(); }
  stopMotor();
}

// Drive in direction `dir`. If untilStall is false the move ends at `target`
// (in position units). If true it runs until the encoder stops (end of travel).
static MoveResult runMove(Dir dir, int32_t target, bool untilStall, uint32_t maxMs) {
  if (vbat < BATT_CUTOFF_V) return MR_BATT;
  if (g_stop) return MR_STOP;
  if (!calibActive) gState = (dir == DIR_OPEN) ? ST_OPENING : ST_CLOSING;

  int spdPct = untilStall ? 45 : S.speed;
  uint8_t baseDuty = dutyFromPct(spdPct);
  if (baseDuty < MOTOR_MIN_DUTY + 10) baseDuty = MOTOR_MIN_DUTY + 10;

  const int32_t startEnc = g_enc;
  int32_t lastEnc = startEnc;
  uint32_t t0 = millis(), tLast = t0, tChange = t0;
  float vel = 0.0f;                          // encoder counts per ms
  MoveResult res = MR_OK;

  digitalWrite(STBY, HIGH);
  motorDrive(dir);
  pwmWrite(MOTOR_MIN_DUTY);
  motorBusy = true;

  for (;;) {
    pump();
    uint32_t now = millis();
    uint32_t dt = now - tLast; tLast = now;
    uint32_t el = now - t0;

    if (g_stop)               { res = MR_STOP;    break; }
    if (el > maxMs)           { res = MR_TIMEOUT; break; }

    int32_t e = g_enc;
    if (e != lastEnc) {
      tChange = now;
      if (dt > 0) vel = 0.8f * vel + 0.2f * (fabsf((float)(e - lastEnc)) / (float)dt);
      lastEnc = e;
      encSeen = true;
    }
    if (!S.encMode) posVirt += (int32_t)dir * (int32_t)dt;

    // stall / missing-encoder detection
    if ((S.encMode || untilStall) && el > (uint32_t)MOTOR_RAMP_UP_MS + 250 && (now - tChange) > STALL_TIMEOUT_MS) {
      res = MR_STALL; break;
    }
    if (untilStall && el > 1500 && e == startEnc) { res = MR_NOENC; break; }

    // ramp shaping
    float up = (el >= (uint32_t)MOTOR_RAMP_UP_MS) ? 1.0f : (float)el / (float)MOTOR_RAMP_UP_MS;
    float dn = 1.0f;
    if (!untilStall) {
      int32_t p = posNow();
      int32_t rem = (dir == DIR_OPEN) ? (target - p) : (p - target);
      if (rem <= 0) { res = MR_OK; break; }
      int32_t decel = S.encMode ? (int32_t)fmaxf((float)S.total / 25.0f, vel * MOTOR_RAMP_DOWN_MS * 0.6f)
                                : (int32_t)(MOTOR_RAMP_DOWN_MS / 2);
      if (decel < 1) decel = 1;
      if (rem < decel) dn = (float)rem / (float)decel;
    }
    float f = up < dn ? up : dn;
    pwmWrite((uint8_t)(MOTOR_MIN_DUTY + (int)((baseDuty - MOTOR_MIN_DUTY) * f)));
    delay(2);
  }

  if (res == MR_STOP) softStop(); else stopMotor();
  motorBusy = false;
  return res;
}

static void jogMotor(Dir dir, uint32_t ms) {
  if (vbat < BATT_CUTOFF_V) { lastErr = "battery too low"; return; }
  if (g_stop) return;
  gState = (dir == DIR_OPEN) ? ST_OPENING : ST_CLOSING;
  motorBusy = true;
  digitalWrite(STBY, HIGH);
  motorDrive(dir);
  uint8_t d = dutyFromPct(S.speed * 7 / 10);
  if (d < MOTOR_MIN_DUTY + 15) d = MOTOR_MIN_DUTY + 15;
  pwmWrite(d);
  uint32_t t0 = millis(), last = t0;
  while (millis() - t0 < ms && !g_stop) {
    pump();
    uint32_t now = millis();
    if (!S.encMode) posVirt += (int32_t)dir * (int32_t)(now - last);
    last = now;
    delay(3);
  }
  stopMotor();
  motorBusy = false;
  savePos();
}

static const char* resultText(MoveResult r) {
  switch (r) {
    case MR_OK:      return "";
    case MR_STOP:    return "stopped";
    case MR_STALL:   return "stalled - check the curtain / limits";
    case MR_TIMEOUT: return "timeout";
    case MR_BATT:    return "battery too low to run the motor";
    case MR_NOENC:   return "no encoder pulses - check wiring on the EXP header";
  }
  return "";
}

static MoveResult moveToPercent(int pct) {
  lastErr = "";
  pct = (int)clampi(pct, 0, 100);
  int32_t target = (int32_t)((int64_t)S.total * pct / 100);
  int32_t p = posNow();
  if (llabs((long long)(target - p)) < MIN_MOVE_UNITS) { setPos(target); savePos(); return MR_OK; }
  Dir dir = (target > p) ? DIR_OPEN : DIR_CLOSE;
  MoveResult r = runMove(dir, target, false, S.encMode ? MAX_RUN_TIME_ENC : MAX_RUN_TIME);
  if (r == MR_OK) setPos(target);
  else if (r == MR_STALL && (pct == 0 || pct == 100) &&
           llabs((long long)(target - posNow())) <= S.total / 10) { setPos(target); r = MR_OK; }  // end stop, not a jam
  else lastErr = resultText(r);
  savePos();
  return r;
}

static bool calibrate() {
  lastErr = "";
  calibActive = true; gState = ST_CALIB;
  bool ok = false;
  MoveResult r = runMove(DIR_CLOSE, 0, true, CAL_TIMEOUT_MS);
  if (r == MR_STALL) {
    int32_t rawClosed = g_enc;
    for (uint32_t t = millis(); millis() - t < 400;) { pump(); delay(5); }
    r = runMove(DIR_OPEN, 0, true, CAL_TIMEOUT_MS);
    if (r == MR_STALL) {
      int32_t rawOpen = g_enc;
      int32_t span = (int32_t)llabs((long long)(rawOpen - rawClosed));
      if (span >= ENC_MIN_SPAN) {
        S.encSign = (rawOpen > rawClosed) ? 1 : -1;
        S.total   = span;
        S.encMode = true;
        encBase   = rawOpen;
        posBase   = span;           // we are at the open end
        savePos(); saveSettings();
        ok = true;
      } else lastErr = "travel too short - did the motor really move the curtain?";
    }
  }
  if (!ok && lastErr.length() == 0) lastErr = String("calibration failed: ") + resultText(r);
  calibActive = false; gState = ST_IDLE;
  return ok;
}

// =============================================================================
//  Commands (queued by the web handlers, executed from loop())
// =============================================================================
enum CmdType : uint8_t { CMD_NONE, CMD_MOVE, CMD_JOG, CMD_CALIB, CMD_LIMIT, CMD_SETPOS };
struct Cmd { CmdType t; int32_t a; int32_t b; } pending = {CMD_NONE, 0, 0};

static bool queueCmd(CmdType t, int32_t a = 0, int32_t b = 0) {
  if (motorBusy || pending.t != CMD_NONE) return false;
  g_stop = false;
  pending.t = t; pending.a = a; pending.b = b;
  return true;
}
static void runPending() {
  Cmd c = pending; pending.t = CMD_NONE;
  lastActivity = millis();
  switch (c.t) {
    case CMD_MOVE:   moveToPercent((int)c.a); break;
    case CMD_JOG:    jogMotor(c.a > 0 ? DIR_OPEN : DIR_CLOSE, (uint32_t)c.b); break;
    case CMD_CALIB:  calibrate(); break;
    case CMD_LIMIT:
      if (c.a == 0) {                       // "set closed here"
        if (S.encMode) { posBase = 0; encBase = g_enc; } else posVirt = 0;
      } else {                              // "set open here"
        int32_t p = posNow();
        if (p >= MIN_MOVE_UNITS) S.total = p; else lastErr = "move away from the closed end first";
      }
      savePos(); saveSettings();
      break;
    case CMD_SETPOS: setPos((int32_t)((int64_t)S.total * clampi(c.a, 0, 100) / 100)); savePos(); break;
    default: break;
  }
  lastActivity = millis();
}

// =============================================================================
//  Time and schedule
// =============================================================================
static time_t eventTime(const SchedEntry& e, time_t base, int dayOffset) {
  struct tm lt; localtime_r(&base, &lt);
  lt.tm_mday += dayOffset; lt.tm_hour = e.h; lt.tm_min = e.m; lt.tm_sec = 0; lt.tm_isdst = -1;
  return mktime(&lt);
}
static bool dayEnabled(const SchedEntry& e, time_t t) {
  struct tm lt; localtime_r(&t, &lt);
  return (e.days >> lt.tm_wday) & 1;
}
static time_t nextEvent(time_t now, int* idxOut) {
  time_t best = 0;
  for (int i = 0; i < MAX_SCHED; i++) {
    const SchedEntry& e = S.sched[i];
    if (!e.en || e.days == 0) continue;
    for (int off = 0; off <= 7; off++) {
      time_t t = eventTime(e, now, off);
      if (t <= now || !dayEnabled(e, t)) continue;
      if (best == 0 || t < best) { best = t; if (idxOut) *idxOut = i; }
      break;
    }
  }
  return best;
}
static bool dueEvent(time_t now, int* idxOut, time_t* tOut) {
  time_t best = 0;
  for (int i = 0; i < MAX_SCHED; i++) {
    const SchedEntry& e = S.sched[i];
    if (!e.en || e.days == 0) continue;
    for (int off = -1; off <= 1; off++) {
      time_t t = eventTime(e, now, off);
      if (!dayEnabled(e, t) || t <= rtcLastEvent) continue;
      long diff = (long)(t - now);
      if (diff < 0) diff = -diff;
      if (diff <= DUE_WINDOW_SEC && (best == 0 || t < best)) { best = t; *idxOut = i; }
    }
  }
  if (best) *tOut = best;
  return best != 0;
}
static bool syncTime(uint32_t timeoutMs) {
  configTzTime(TIMEZONE_STRING, "pool.ntp.org", "time.cloudflare.com", "time.google.com");
  uint32_t t0 = millis();
  struct tm tm;
  while (millis() - t0 < timeoutMs) {
    if (getLocalTime(&tm, 250) && timeValid()) { rtcLastSync = time(nullptr); return true; }
    if (serverUp) pump();
  }
  return false;
}

// =============================================================================
//  WiFi
// =============================================================================
static bool connectSTA() {
  if (S.ssid.length() == 0) return false;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(S.ssid.c_str(), S.pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_CONNECT_TIMEOUT_MS) delay(100);
  return WiFi.status() == WL_CONNECTED;
}
static void startAP() {
  uint8_t mac[6]; WiFi.macAddress(mac);
  char ssid[24]; snprintf(ssid, sizeof(ssid), "%s%02X%02X", AP_SSID_PREFIX, mac[4], mac[5]);
  WiFi.mode(WIFI_AP_STA);                 // AP + STA so the setup page can scan for networks
  WiFi.softAP(ssid, deviceKey.c_str());
  delay(150);
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true;
}

// =============================================================================
//  Web server
// =============================================================================
static void sendJson(const String& s, int code = 200) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", s);
}
static void touch() { lastActivity = millis(); }
static const char* stateName() {
  switch (gState) { case ST_OPENING: return "opening"; case ST_CLOSING: return "closing"; case ST_CALIB: return "calibrating"; default: return "idle"; }
}
static String nextEventStr(time_t now) {
  if (!timeValid()) return "";
  int idx = -1; time_t t = nextEvent(now, &idx);
  if (!t) return "";
  struct tm lt; localtime_r(&t, &lt);
  char b[40]; strftime(b, sizeof(b), "%a %H:%M", &lt);
  return String(b) + " -> " + String(S.sched[idx].pct) + "%";
}
static String buildStatus() {
  time_t now = time(nullptr);
  char tb[24] = "";
  if (timeValid()) { struct tm lt; localtime_r(&now, &lt); strftime(tb, sizeof(tb), "%Y-%m-%d %H:%M:%S", &lt); }
  int32_t p = clampi(posNow(), 0, S.total);
  long sleepIn = (long)(((long)windowMs - (long)(millis() - lastActivity)) / 1000);
  if (sleepIn < 0) sleepIn = 0;
  String j; j.reserve(1400);
  j += "{\"fw\":\"" FW_VERSION "\"";
  j += ",\"pos\":" + String(p) + ",\"total\":" + String(S.total) + ",\"pct\":" + String(pctNow());
  j += ",\"mode\":\"" + String(S.encMode ? "encoder" : "time") + "\",\"cal\":" + String(S.encMode ? "true" : "false");
  j += ",\"state\":\"" + String(stateName()) + "\"";
  j += ",\"vbat\":" + String(vbat, 2) + ",\"batpct\":" + String(batteryPercent(vbat));
  j += ",\"low\":" + String(BATT_LOW_V, 2) + ",\"cutoff\":" + String(BATT_CUTOFF_V, 2);
  j += ",\"charging\":" + String(charging ? "true" : "false");
  j += ",\"rssi\":" + String(staUp ? WiFi.RSSI() : 0);
  j += ",\"ip\":\"" + (apMode ? WiFi.softAPIP().toString() : (staUp ? WiFi.localIP().toString() : String("-"))) + "\"";
  j += ",\"time\":\"" + String(tb) + "\",\"next\":\"" + nextEventStr(now) + "\"";
  j += ",\"enc\":" + String((int32_t)g_enc) + ",\"encseen\":" + String(encSeen ? "true" : "false");
  j += ",\"stay\":" + String(stayAwake ? "true" : "false") + ",\"sleepin\":" + String(sleepIn);
  j += ",\"wake\":\"" + String(wakeName) + "\",\"boots\":" + String(rtcBootCount) + ",\"up\":" + String(millis() / 1000);
  j += ",\"err\":\"" + jsonEsc(lastErr) + "\"";
  j += ",\"wifi\":{\"mode\":\"" + String(apMode ? "ap" : "sta") + "\",\"ssid\":\"" + jsonEsc(S.ssid.length() ? S.ssid : String("-")) + "\"}";
  j += ",\"set\":{\"inv\":" + String(S.invert ? 1 : 0) + ",\"spd\":" + String(S.speed) + ",\"win\":" + String(S.windowSec) + "}";
  j += ",\"sched\":[";
  for (int i = 0; i < MAX_SCHED; i++) {
    const SchedEntry& e = S.sched[i];
    if (i) j += ",";
    j += "{\"en\":" + String(e.en ? 1 : 0) + ",\"h\":" + String(e.h) + ",\"m\":" + String(e.m) + ",\"d\":" + String(e.days) + ",\"p\":" + String(e.pct) + "}";
  }
  j += "]}";
  return j;
}

static void replyQueued(bool ok) { sendJson(ok ? "{\"ok\":true}" : "{\"ok\":false,\"err\":\"busy - wait for the current move or press STOP\"}"); }

static void hRoot()    { touch(); server.send_P(200, "text/html", INDEX_HTML); }
static void hStatus()  { touch(); sendJson(buildStatus()); }
static void hOpen()    { touch(); replyQueued(queueCmd(CMD_MOVE, 100)); }
static void hClose()   { touch(); replyQueued(queueCmd(CMD_MOVE, 0)); }
static void hMove()    { touch(); replyQueued(queueCmd(CMD_MOVE, server.arg("pct").toInt())); }
static void hStop()    { touch(); g_stop = true; pending.t = CMD_NONE; sendJson("{\"ok\":true}"); }
static void hJog() {
  touch();
  int ms = (int)clampi(server.arg("ms").toInt(), 50, 1500);
  replyQueued(queueCmd(CMD_JOG, server.arg("dir") == "open" ? 1 : -1, ms));
}
static void hCalib()   { touch(); replyQueued(queueCmd(CMD_CALIB)); }
static void hLimit()   { touch(); replyQueued(queueCmd(CMD_LIMIT, server.arg("which") == "open" ? 1 : 0)); }
static void hSetPos()  { touch(); replyQueued(queueCmd(CMD_SETPOS, server.arg("pct").toInt())); }
static void hSched() {
  touch();
  int i = server.arg("i").toInt();
  if (i < 0 || i >= MAX_SCHED) { sendJson("{\"ok\":false}", 400); return; }
  SchedEntry e;
  e.en   = server.arg("en").toInt() != 0;
  e.h    = (uint8_t)clampi(server.arg("h").toInt(), 0, 23);
  e.m    = (uint8_t)clampi(server.arg("m").toInt(), 0, 59);
  e.days = (uint8_t)(server.arg("d").toInt() & 0x7F);
  e.pct  = (uint8_t)clampi(server.arg("p").toInt(), 0, 100);
  S.sched[i] = e; saveSettings();
  if (timeValid() && time(nullptr) > rtcLastEvent) rtcLastEvent = time(nullptr);  // don't fire a just-passed time
  sendJson("{\"ok\":true}");
}
static void hSettings() {
  touch();
  S.invert    = server.arg("inv").toInt() != 0;
  S.speed     = (uint8_t)clampi(server.arg("spd").toInt(), 30, 100);
  S.windowSec = (uint8_t)clampi(server.arg("win").toInt(), 20, 255);
  saveSettings();
  sendJson("{\"ok\":true}");
}
static void hWifi() {
  touch();
  String ssid = server.arg("ssid");
  if (ssid.length() == 0 || ssid.length() > 32) { sendJson("{\"ok\":false}", 400); return; }
  S.ssid = ssid; S.pass = server.arg("pass");
  saveSettings();
  sendJson("{\"ok\":true}");
  restartAt = millis() + 1200;
}
static void hScan() {
  touch();
  int n = WiFi.scanNetworks(false, false);
  String j = "{\"nets\":[";
  int shown = 0;
  for (int i = 0; i < n && shown < 15; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0) continue;
    if (shown++) j += ",";
    j += "{\"s\":\"" + jsonEsc(s) + "\",\"r\":" + String(WiFi.RSSI(i)) + "}";
  }
  j += "]}";
  WiFi.scanDelete();
  sendJson(j);
}
static void hStay() {
  touch();
  stayAwake = server.arg("on").toInt() != 0;
  stayUntil = millis() + 30UL * 60UL * 1000UL;
  sendJson("{\"ok\":true}");
}
static void hReboot() { touch(); sendJson("{\"ok\":true}"); restartAt = millis() + 600; }
static void hNotFound() {
  if (apMode) {                              // captive portal: send every unknown URL to the setup page
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
    return;
  }
  server.send(404, "text/plain", "not found");
}
// In setup mode the WPA2 password protects the portal; on your network require a login
static bool authed() {
  if (apMode || server.authenticate(WEB_USER, deviceKey.c_str())) return true;
  server.requestAuthentication();
  return false;
}
static void route(const char* uri, void (*fn)()) {
  server.on(uri, [fn]() { if (authed()) fn(); });
}
static void setupRoutes() {
  route("/", hRoot);
  route("/api/status", hStatus);
  route("/api/open", hOpen);
  route("/api/close", hClose);
  route("/api/move", hMove);
  route("/api/stop", hStop);
  route("/api/jog", hJog);
  route("/api/calibrate", hCalib);
  route("/api/setlimit", hLimit);
  route("/api/setpos", hSetPos);
  route("/api/schedule", hSched);
  route("/api/settings", hSettings);
  route("/api/wifi", hWifi);
  route("/api/scan", hScan);
  route("/api/stay", hStay);
  route("/api/reboot", hReboot);
  server.onNotFound(hNotFound);
}

// =============================================================================
//  Deep sleep
// =============================================================================
[[noreturn]] static void sleepNow() {
  stopMotor();
  savePos();
  time_t now = time(nullptr);
  uint32_t sleepSec;
  if (timeValid()) {
    int idx = -1; time_t nx = nextEvent(now, &idx);
    if (nx) {
      long rem = (long)(nx - now);
      long d = (rem > 150) ? rem / 2 : rem - SCHEDULE_GUARD_SEC;   // halving keeps RTC clock drift small
      sleepSec = (uint32_t)(d < 5 ? 5 : (d > (long)MAX_SLEEP_SEC ? (long)MAX_SLEEP_SEC : d));
    } else sleepSec = MAX_SLEEP_SEC;
  } else sleepSec = UNSYNCED_RETRY_SEC;

  // the wake button must be released, otherwise the level wake-up fires immediately
  uint32_t t0 = millis();
  while (digitalRead(WAKE_BUTTON_PIN) == LOW && millis() - t0 < 5000) delay(20);

  if (serverUp) server.stop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  esp_sleep_enable_timer_wakeup((uint64_t)sleepSec * 1000000ULL);
#if ESP_IDF_VERSION_MAJOR >= 6
  esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << WAKE_BUTTON_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);
#else
  esp_deep_sleep_enable_gpio_wakeup(1ULL << WAKE_BUTTON_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);
#endif
  digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW); digitalWrite(STBY, LOW);
  gpio_hold_en((gpio_num_t)STBY);          // keep the driver in standby while the chip sleeps
  ledOffForSleep();
  gpio_deep_sleep_hold_en();
  Serial.printf("sleep %us\n", (unsigned)sleepSec);
  Serial.flush();
  esp_deep_sleep_start();
  for (;;) {}
}

// =============================================================================
//  Boot
// =============================================================================
// Schedules must also run while the board is awake
static void checkSchedule() {
  if (motorBusy || pending.t != CMD_NONE || otaActive || !timeValid()) return;
  time_t now = time(nullptr), et = 0;
  int idx = -1;
  if (!dueEvent(now, &idx, &et) || et > now) return;
  rtcLastEvent = et;
  g_stop = false;
  moveToPercent(S.sched[idx].pct);
  lastActivity = millis();
}
static void runScheduledWake() {
  time_t now = time(nullptr);
  if (timeValid()) {
    int idx = -1; time_t et = 0;
    if (dueEvent(now, &idx, &et) && et <= now + 20) {   // too early (clock drift)? sleep again and retry
      while (time(nullptr) < et) delay(100);
      rtcLastEvent = et;
      g_stop = false;
      Serial.printf("schedule %d -> %u%%\n", idx, S.sched[idx].pct);
      moveToPercent(S.sched[idx].pct);
    }
  }
  bool need = !timeValid() || rtcLastSync == 0 || (now - rtcLastSync) > (time_t)NTP_RESYNC_SEC;
  if (need && S.ssid.length() > 0) {
    if (connectSTA()) syncTime(10000);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }
}

void setup() {
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)STBY);
  gpio_hold_dis((gpio_num_t)8);              // status LED
  pinMode(STBY, OUTPUT); digitalWrite(STBY, LOW);
  pinMode(AIN1, OUTPUT); digitalWrite(AIN1, HIGH);
  pinMode(AIN2, OUTPUT); digitalWrite(AIN2, LOW);
  PWM_ATTACH(); PWM_WRITE(0);
  pinMode(WAKE_BUTTON_PIN, INPUT_PULLUP);
  pinMode(CHRG_STAT_PIN, INPUT);
  pinMode(ENC_A_PIN, INPUT_PULLUP);
  pinMode(ENC_B_PIN, INPUT_PULLUP);
  analogSetPinAttenuation(BATTERY_ADC, ADC_11db);

  Serial.begin(115200);
  rtcBootCount++;
  tzInit();
  loadSettings();
  loadKey();

  // encoder
  g_prev = (uint8_t)((gpio_get_level((gpio_num_t)ENC_A_PIN) << 1) | gpio_get_level((gpio_num_t)ENC_B_PIN));
  attachInterrupt(digitalPinToInterrupt(ENC_A_PIN), encISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B_PIN), encISR, CHANGE);
  if (S.encMode) { posBase = S.pos; encBase = g_enc; } else { posVirt = S.pos; }

  vbat = readBattery();
  charging = readCharging();

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool timerWake  = (cause == ESP_SLEEP_WAKEUP_TIMER);
  bool buttonWake = (cause == ESP_SLEEP_WAKEUP_GPIO);
  wakeName = timerWake ? "timer" : (buttonWake ? "button" : "power-on");
  Serial.printf("\nVerhoBot V2 %s | wake=%s | vbat=%.2fV | pos=%d/%d (%s)\n", FW_VERSION, wakeName, vbat, S.pos, S.total, S.encMode ? "encoder" : "time");

  ledStart();

  if (timerWake) { runScheduledWake(); sleepNow(); }

  if (buttonWake) {                              // toggle the curtain right away
    delay(30);
    g_stop = false;
    moveToPercent(pctNow() < 50 ? 100 : 0);
  }

  bool ok = connectSTA();
  if (ok) {
    staUp = true;
    syncTime(8000);
    if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
    ArduinoOTA.setHostname(HOSTNAME);
    ArduinoOTA.setPassword(deviceKey.c_str());
    ArduinoOTA.onStart([]() { otaActive = true; stopMotor(); });
    ArduinoOTA.onEnd([]() { otaActive = false; });
    ArduinoOTA.onError([](ota_error_t) { otaActive = false; });
    ArduinoOTA.begin();
  } else {
    startAP();
  }
  setupRoutes();
  server.begin();
  serverUp = true;
  windowMs = apMode ? AP_FALLBACK_TIMEOUT_MS : (buttonWake ? (uint32_t)S.windowSec * 1000UL : POWERON_WINDOW_MS);
  lastActivity = millis();
  Serial.printf("web: %s\n", apMode ? WiFi.softAPIP().toString().c_str() : WiFi.localIP().toString().c_str());
}

void loop() {
  pump();
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) { stopMotor(); delay(100); ESP.restart(); }
  if (pending.t != CMD_NONE) runPending();

  static uint32_t tBat = 0;
  if (!motorBusy && millis() - tBat > 5000) { tBat = millis(); vbat = readBattery(); charging = readCharging(); }

  if (otaActive) lastActivity = millis();
  // repeat the key so it can be read after opening the USB serial monitor
  static uint32_t tKey = 0;
  if (strcmp(wakeName, "power-on") == 0 && millis() < POWERON_WINDOW_MS && millis() - tKey > 10000) {
    tKey = millis();
    Serial.printf("login: %s / %s\n", WEB_USER, deviceKey.c_str());
  }
  checkSchedule();
  if (stayAwake && (int32_t)(millis() - stayUntil) >= 0) stayAwake = false;
  if (!stayAwake && !motorBusy && (millis() - lastActivity) > windowMs) sleepNow();
  delay(2);
}
