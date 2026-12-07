/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*
  Example using M5UnitUnified for UnitReflectiveIR (U175)
*/
#include <M5Unified.h>
#include <M5UnitUnified.h>
#include <M5UnitUnifiedINFRARED.h>
#include <M5Utility.h>
#include <wiring/m5_unit_unified_infrared_wiring.hpp>  // board-aware connection helpers (include last)

namespace {
auto& lcd = M5.Display;
m5::unit::UnitUnified Units;
m5::unit::UnitReflectiveIR unit;

uint32_t detect_count{};

// Analog-only refresh interval (detection changes are drawn immediately)
constexpr uint32_t DRAW_INTERVAL_LCD_MS{200};
constexpr uint32_t DRAW_INTERVAL_EPD_MS{2000};  // e-paper refreshes slowly
uint32_t draw_interval_ms{DRAW_INTERVAL_LCD_MS};

bool drawn_detected{};  // Detection state last drawn on the screen
m5::utility::elapsed_time_t last_draw_ms{};

LGFX_Sprite sprite;

// Palette indices
constexpr uint8_t PAL_GREEN{0};
constexpr uint8_t PAL_BLUE{1};
constexpr uint8_t PAL_WHITE{2};

void update_display(const bool detected, const uint16_t analog)
{
    const auto w = sprite.width();
    const auto h = sprite.height();

    // Background color
    sprite.fillSprite(detected ? PAL_BLUE : PAL_GREEN);
    sprite.setTextColor(PAL_WHITE);
    sprite.setTextDatum(middle_center);

    // Adaptive text size based on screen width
    const float text_scale_large = (w >= 480) ? 4.0f : (w >= 200) ? 3.0f : 1.5f;
    const float text_scale_small = (w >= 480) ? 3.0f : (w >= 200) ? 2.0f : 1.0f;

    const auto cx = w / 2;
    const auto cy = h / 2;

    // Line 0: Unit label
    sprite.setTextSize(text_scale_small);
    const auto line_h = sprite.fontHeight() + 4;
    sprite.drawString("UnitReflectiveIR", cx, cy - line_h * 2);

    // Line 1: Detection status
    sprite.setTextSize(text_scale_large);
    sprite.drawString(detected ? "DETECTED" : "CLEAR", cx, cy - line_h);

    // Line 2: Analog raw value (lower is closer)
    sprite.setTextSize(text_scale_small);
    char buf[32];
    snprintf(buf, sizeof(buf), "Analog: %u", analog);
    sprite.drawString(buf, cx, cy);

    // Line 3: Count
    snprintf(buf, sizeof(buf), "Count: %lu", (unsigned long)detect_count);
    sprite.drawString(buf, cx, cy + line_h);

    lcd.startWrite();
    sprite.pushSprite(&lcd, 0, 0);
    lcd.endWrite();

    drawn_detected = detected;
    last_draw_ms   = m5::utility::millis();
}

}  // namespace

void setup()
{
    M5.begin();
    M5.setTouchButtonHeightByRatio(100);

    draw_interval_ms = lcd.isEPD() ? DRAW_INTERVAL_EPD_MS : DRAW_INTERVAL_LCD_MS;

    // The screen shall be in landscape mode
    if (lcd.height() > lcd.width()) {
        lcd.setRotation(1);
    }

    // Create sprite for flicker-free rendering (minimal memory: 4-bit palette)
    sprite.setColorDepth(4);
    sprite.setPsram(false);
    if (!sprite.createSprite(lcd.width(), lcd.height())) {
        // Fallback to PSRAM for large screens (e.g. Tab5)
        sprite.setPsram(true);
        sprite.createSprite(lcd.width(), lcd.height());
    }
    sprite.createPalette();
    sprite.setPaletteColor(PAL_GREEN, TFT_DARKGREEN);
    sprite.setPaletteColor(PAL_BLUE, TFT_BLUE);
    sprite.setPaletteColor(PAL_WHITE, TFT_WHITE);

    // UnitReflectiveIR uses both signal pins as inputs: analog output on RX, digital output on TX (PortB preferred)
    if (!m5::unit::wiring::addGPIO(Units, unit) || !Units.begin()) {
        M5_LOGE("Failed to begin");
        m5::unit::wiring::failStop();
    }

    M5_LOGI("M5UnitUnified initialized");
    M5_LOGI("%s", Units.debugInfo().c_str());
    update_display(false, 0);
}

void loop()
{
    M5.update();
    Units.update();

    if (unit.updated()) {
        if (unit.wasDetected()) {
            ++detect_count;
            M5_LOGI("Detected (count: %lu)", (unsigned long)detect_count);
        }
        if (unit.wasReleased()) {
            M5_LOGI("Released");
        }
        const bool detected   = unit.isDetected();
        const uint16_t analog = unit.analog();
        M5.Log.printf(">Analog:%u\n>Detected:%u\n", analog, detected ? 1u : 0u);

        // Redraw at once when the detection state (and with it the count) changes; otherwise refresh the
        // analog value at most every draw_interval_ms
        if (detected != drawn_detected || m5::utility::elapsedSince(last_draw_ms) >= draw_interval_ms) {
            update_display(detected, analog);
        }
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
