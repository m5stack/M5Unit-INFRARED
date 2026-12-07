/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*
  Example of using the GPIO infrared units via UnitPbHub
  Core ---> PbHub -+--> ch:3 UnitPIR          (AS312)
                   |
                   +--> ch:4 UnitOP           (ITR9606, UnitOP90 / UnitOP180)
                   |
                   +--> ch:5 UnitReflectiveIR (U175)

  NOTICE:
  - UnitTmosPIR (I2C) and UnitIR (RMT) cannot be used via PbHub.
  - A channel with no unit connected still begins successfully (GPIO input), so it just shows a constant state.
*/
#include <M5Unified.h>
#include <M5UnitUnified.h>
#include <M5UnitUnifiedINFRARED.h>
#include <M5UnitUnifiedHUB.h>  // UnitPbHub
#include <M5Utility.h>
#include <wiring/m5_unit_unified_infrared_wiring.hpp>  // board-aware connection helpers (include last)

namespace {
auto& lcd = M5.Display;
m5::unit::UnitUnified Units;
m5::unit::UnitPbHub hub;
m5::unit::UnitPIR pir;                  // ch:3
m5::unit::UnitOP op;                    // ch:4
m5::unit::UnitReflectiveIR reflective;  // ch:5

enum Line : uint8_t { LineTitle, LinePIR, LineOP, LineReflectiveIR, LineMax };

void draw_line(const Line line, const char* text, const bool active = false)
{
    const int32_t y = lcd.fontHeight() * line;
    lcd.startWrite();
    lcd.fillRect(0, y, lcd.width(), lcd.fontHeight(), active ? TFT_BLUE : TFT_BLACK);
    lcd.setTextColor(TFT_WHITE, active ? TFT_BLUE : TFT_BLACK);
    lcd.drawString(text, 0, y);
    lcd.endWrite();
}

void draw_pir()
{
    draw_line(LinePIR, pir.isDetected() ? "PIR: DETECTED" : "PIR: --", pir.isDetected());
}

void draw_op()
{
    draw_line(LineOP, op.isDetected() ? "OP : BLOCKED" : "OP : CLEAR", op.isDetected());
}

void draw_reflective()
{
    char buf[32]{};
    snprintf(buf, sizeof(buf), "RIR: %s %4u", reflective.isDetected() ? "DETECTED" : "--", reflective.analog());
    draw_line(LineReflectiveIR, buf, reflective.isDetected());
}

}  // namespace

void setup()
{
    M5.begin();
    M5.setTouchButtonHeightByRatio(100);

    // The screen shall be in landscape mode
    if (lcd.height() > lcd.width()) {
        lcd.setRotation(1);
    }
    lcd.setTextSize(lcd.width() >= 480 ? 3 : (lcd.width() >= 240 ? 2 : 1));

    if (!hub.add(pir, 3) ||         // PbHub ch:3 -> UnitPIR
        !hub.add(op, 4) ||          // PbHub ch:4 -> UnitOP
        !hub.add(reflective, 5)) {  // PbHub ch:5 -> UnitReflectiveIR
        M5_LOGE("Failed to add children");
        m5::unit::wiring::failStop();
    }

    // Board-aware I2C for the PbHub: NessoN1 -> PortB GROVE (SoftwareI2C), NanoC6/NanoH2 -> Ex_I2C,
    // others -> Wire. The units are reached through the hub (added above), so only the hub is added here.
    if (!m5::unit::wiring::addI2C(Units, hub) || !Units.begin()) {
        M5_LOGE("Failed to begin");
        M5_LOGW("%s", Units.debugInfo().c_str());
        m5::unit::wiring::failStop();
    }

    M5_LOGI("M5UnitUnified initialized");
    M5_LOGI("%s", Units.debugInfo().c_str());

    lcd.fillScreen(TFT_BLACK);
    draw_line(LineTitle, "INFRARED via PbHub");
    draw_pir();
    draw_op();
    draw_reflective();
}

void loop()
{
    M5.update();
    Units.update();

    if (pir.updated()) {
        if (pir.wasDetected()) {
            M5_LOGI("PIR detected");
        }
        if (pir.wasReleased()) {
            M5_LOGI("PIR released");
        }
        M5.Log.printf(">PIR_Detected:%u\n", pir.isDetected() ? 1u : 0u);
        draw_pir();
    }
    if (op.updated()) {
        if (op.wasDetected()) {
            M5_LOGI("OP blocked");
        }
        if (op.wasReleased()) {
            M5_LOGI("OP cleared");
        }
        M5.Log.printf(">OP_Blocked:%u\n", op.isDetected() ? 1u : 0u);
        draw_op();
    }
    if (reflective.updated()) {
        if (reflective.wasDetected()) {
            M5_LOGI("ReflectiveIR detected");
        }
        if (reflective.wasReleased()) {
            M5_LOGI("ReflectiveIR released");
        }
        M5.Log.printf(">ReflectiveIR_Analog:%u\n>ReflectiveIR_Detected:%u\n", reflective.analog(),
                      reflective.isDetected() ? 1u : 0u);
        draw_reflective();
    }
}

#if !defined(ARDUINO)
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_timer.h>

#if CONFIG_FREERTOS_UNICORE
static inline void feedIdleTaskPeriodically(void)
{
    constexpr uint32_t FEED_INTERVAL_MS{2000};
    constexpr TickType_t FEED_SLEEP_TICKS{pdMS_TO_TICKS(5)};
    static uint32_t s_last_feed_ms{};
    const uint32_t now_ms{static_cast<uint32_t>(esp_timer_get_time() / 1000)};
    if (now_ms - s_last_feed_ms >= FEED_INTERVAL_MS) {
        s_last_feed_ms = now_ms;
        vTaskDelay(FEED_SLEEP_TICKS);
    }
}
#endif

extern "C" void app_main(void)
{
    setup();
    for (;;) {
#if CONFIG_FREERTOS_UNICORE
        feedIdleTaskPeriodically();
#endif
        loop();
    }
}
#endif
