#pragma once
// Status light: onboard blue LED (GPIO8, active low). Runs in its own task so it
// keeps animating while the motor or Wi-Fi code is blocking.
#define LED_PIN   8
#define LED_MAX   700          // peak brightness 0..1023; lower it for bedrooms

static volatile bool ledSleeping = false;
static TaskHandle_t  ledHandle = nullptr;

static void ledSet(int level) {            // perceptual 0..1023, gamma corrected
  level = constrain(level, 0, 1023);
  ledcWrite(LED_PIN, 1023 - (level * level) / 1023);
}
static int ledTri(uint32_t t, uint32_t period) {      // smooth 0..LED_MAX..0
  uint32_t p = t % period, h = period / 2;
  return (int)((p < h ? p : period - p) * LED_MAX / h);
}
static void ledTask(void*) {
  const bool quiet = strcmp(wakeName, "timer") == 0;  // clock-check wakes stay dark
  const uint32_t born = millis();
  while (!ledSleeping) {
    uint32_t t = millis();
    int v;
    if (otaActive)                 v = (t / 60) % 2 ? LED_MAX : 0;                   // updating: flicker
    else if (motorBusy)            v = 120 + ledTri(t, 360);                          // working: fast pulse
    else if (quiet)                v = 0;
    else if (t - born < 900)       v = ledTri(t - born, 300);                         // wake: 3 swells
    else if (vbat > 0.5f && vbat < BATT_LOW_V) v = (t % 3000) < 80 ? LED_MAX / 2 : 0; // low battery
    else if (lastErr.length())     v = (t % 1500) < 600 && (t / 100) % 2 == 0 ? LED_MAX : 0; // error: 3 blinks
    else if (apMode)               v = (t % 1200) < 100 || ((t % 1200) > 220 && (t % 1200) < 320) ? LED_MAX : 0; // setup
    else if (!staUp)               v = ledTri(t, 600);                                // connecting
    else if (charging)             v = 60 + ledTri(t, 5000) * 3 / 4;                  // charging: slow swell
    else                           v = 25 + ledTri(t, 2600) / 2;                      // ready: breathing
    ledSet(v);
    vTaskDelay(pdMS_TO_TICKS(15));
  }
  ledSet(0);
  ledHandle = nullptr;
  vTaskDelete(nullptr);
}
static void ledStart() {
  ledcAttach(LED_PIN, 5000, 10);
  ledSet(0);
  xTaskCreate(ledTask, "led", 3072, nullptr, 2, &ledHandle);
}
static void ledOffForSleep() {
  ledSleeping = true;
  while (ledHandle) delay(5);
  ledcDetach(LED_PIN);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);                 // HIGH = off
  gpio_hold_en((gpio_num_t)LED_PIN);
}
