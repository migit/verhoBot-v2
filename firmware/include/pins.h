#ifndef PINS_H
#define PINS_H
// =============================================================================
//  VerhoBot V2  -  pin map (PCB rev 0.3) and firmware tuning
// =============================================================================

// ---- Motor Driver (TB6612FNG, channels A and B are ganged on the PCB) --------
#define AIN1    2    // GPIO2 is a strapping pin: the PCB has a 10k pull-up. Idle level = HIGH.
#define AIN2    3
#define PWMA    4
#define STBY    5    // 100k pull-down on the PCB; held LOW through deep sleep

// ---- Battery voltage divider (100k / 93.1k) -----------------------------------
#define BATTERY_ADC 0
#define BATTERY_CAL          2.08f   // voltage divider factor (measured: 2.074 + a little ADC error)
#define ADC_SAMPLES          16

// ---- Wake button (must be GPIO0-5 for deep-sleep wake on the ESP32-C3) --------
// The SuperMini's own BOOT button (GPIO9) cannot wake from deep sleep, so the
// PCB has a separate button on GPIO1 (100k pull-up to 3V3, button to GND).
#define WAKE_BUTTON_PIN 1

// ---- V2 additions ---------------------------------------------------------------
#define CHRG_STAT_PIN 10   // MCP/NCP73831 STAT (open-drain, 100k pull-up): LOW = charging
#define ENC_A_PIN     6    // EXP header pin 3 (encoder channel A)
#define ENC_B_PIN     7    // EXP header pin 4 (encoder channel B)
// Note: the encoder module is powered from the 3V3 pin of the EXP header and keeps
// drawing current in deep sleep. Unplug its VCC for long battery life, or use a
// load switch in a later hardware revision.

// ---- Motor timing / limits -------------------------------------------------------
#define CURTAIN_TRAVEL_TIME  4000   // ms for full travel in TIME mode (no encoder calibration yet)
#define MAX_RUN_TIME         8000   // ms safety cutoff in TIME mode
#define MAX_RUN_TIME_ENC    25000   // ms safety cutoff in ENCODER mode
#define CAL_TIMEOUT_MS      40000   // ms per direction while auto-calibrating
#define MIN_MOVE_UNITS          3   // ignore moves smaller than this (counts or ms)

// ---- Motor PWM (soft start / soft stop) --------------------------------------------
#define PWM_FREQ              20000  // 20 kHz, above audible range
#define PWM_RESOLUTION_BITS   8      // duty range 0-255
#define PWM_MAX_DUTY          ((1 << PWM_RESOLUTION_BITS) - 1)
#define PWM_CHANNEL           0      // only used on arduino-esp32 core < 3.0
#define MOTOR_RAMP_UP_MS      300    // time to reach full speed from stop
#define MOTOR_RAMP_DOWN_MS    300    // time to decelerate before a stop
#define MOTOR_MIN_DUTY        60     // duty floor while ramping (below this the motor may stall)
#define DEFAULT_SPEED_PCT     80     // default cruise speed (percent of full duty)

// ---- Encoder / stall detection ----------------------------------------------------
#define STALL_TIMEOUT_MS      700    // no encoder counts for this long while driving = stalled
#define ENC_MIN_SPAN          20     // calibration fails if the travel is shorter than this many counts

// ---- Battery thresholds (V, measured at idle) -------------------------------------
#define BATT_LOW_V            3.55f  // warn in the UI below this
#define BATT_CUTOFF_V         3.35f  // refuse to run the motor below this

// ---- Schedule ---------------------------------------------------------------------
#define MAX_SCHED             8      // schedule slots

// ---- Timezone (POSIX TZ string) ---------------------------------------------------
// Default: Europe/Helsinki (EET/EEST with automatic DST).
// Change this if you build VerhoBot outside Finland.
// Reference table: https://github.com/nayarsystems/posix_tz_db
#define TIMEZONE_STRING "EET-2EEST,M3.5.0/3,M10.5.0/4"

// ---- WiFi connection / recovery timing ----------------------------------------------
#define WIFI_CONNECT_TIMEOUT_MS   15000              // how long to try joining the saved network
#define AP_FALLBACK_TIMEOUT_MS    (5UL*60UL*1000UL)  // setup portal stays up this long, then back to sleep
#define UNSYNCED_RETRY_SEC        (15UL*60UL)        // retry interval when NTP sync fails
#define NTP_RESYNC_SEC            (24UL*3600UL)      // re-sync the clock about once a day
#define MAX_SLEEP_SEC             (2UL*3600UL)       // never sleep longer than this (limits RTC clock drift)
#define SCHEDULE_GUARD_SEC        4                  // wake this many seconds early
#define DUE_WINDOW_SEC            90                 // an event counts as "due" within +/- this many seconds
#define POWERON_WINDOW_MS         (5UL*60UL*1000UL)  // awake time after power-on / USB reset
#define DEFAULT_WEB_WINDOW_SEC    60                 // awake time after a button wake

// ---- Network names ------------------------------------------------------------------
#define HOSTNAME        "verhobot"         // http://verhobot.local
#define AP_SSID_PREFIX  "VerhoBot-"        // setup access point: VerhoBot-XXXX (WPA2, password = device key)
#define WEB_USER         "admin"            // password = per-device key, printed on serial

#endif
