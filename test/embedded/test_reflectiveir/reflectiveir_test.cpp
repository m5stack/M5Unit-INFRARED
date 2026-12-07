/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*
  UnitTest for UnitReflectiveIR (U175, IR LED + phototransistor + LM393)
*/
#include <gtest/gtest.h>
#include <M5Unified.h>
#include <M5UnitUnified.hpp>
#include <googletest/test_template.hpp>
#include <googletest/test_helper.hpp>
#include <unit/unit_ReflectiveIR.hpp>

using namespace m5::unit::googletest;
using namespace m5::unit;
using namespace m5::unit::reflective_ir;

namespace {
// Generous tolerance for the measured update interval (scheduling jitter).
constexpr uint32_t INTERVAL_MARGIN_MS{10U};
// 12-bit ADC full scale
constexpr uint16_t ADC_MAX{4095U};
// Target conditions for EdgeFlagsSurviveDiscardWithTarget
constexpr uint32_t TARGET_WAIT_MS{10000U};
constexpr uint32_t TARGET_DISTANCE_CM_MIN{1U};
constexpr uint32_t TARGET_DISTANCE_CM_MAX{3U};

uint32_t lower_bound(const uint32_t expected)
{
    return expected > INTERVAL_MARGIN_MS ? expected - INTERVAL_MARGIN_MS : 0U;
}
uint32_t upper_bound(const uint32_t expected)
{
    return expected + INTERVAL_MARGIN_MS;
}
}  // namespace

class TestReflectiveIR : public GPIOComponentTestBase<UnitReflectiveIR> {
protected:
    virtual UnitReflectiveIR* get_instance() override
    {
        return new m5::unit::UnitReflectiveIR();
    }
};

// --- pure-API tests (no hardware required) ---

TEST(ReflectiveIRConfig, Defaults)
{
    UnitReflectiveIR::config_t cfg{};
    EXPECT_TRUE(cfg.start_periodic);
    EXPECT_EQ(cfg.interval_ms, reflective_ir::DEFAULT_INTERVAL_MS);
}

// --- HW-in-loop tests (require GPIO adapter to be wired to U175) ---

TEST_F(TestReflectiveIR, BasicProperties)
{
    SCOPED_TRACE(ustr);
    EXPECT_STREQ(unit->deviceName(), "UnitReflectiveIR");
    EXPECT_TRUE(unit->canAccessGPIO());
    EXPECT_FALSE(unit->canAccessI2C());
    EXPECT_TRUE(unit->inPeriodic());  // default config starts periodic
}

TEST_F(TestReflectiveIR, ConfigRoundTrip)
{
    SCOPED_TRACE(ustr);

    auto cfg           = unit->config();
    cfg.start_periodic = false;
    cfg.interval_ms    = 123;
    unit->config(cfg);

    auto out = unit->config();
    EXPECT_FALSE(out.start_periodic);
    EXPECT_EQ(out.interval_ms, 123U);
}

// begin() applies every field of config_t: check it with the default and with non-default values
struct BeginConfigParams {
    bool start_periodic;
    uint32_t interval_ms;
};

class TestReflectiveIRBeginConfig : public GPIOComponentTestBase<UnitReflectiveIR>,
                                    public ::testing::WithParamInterface<BeginConfigParams> {
protected:
    virtual UnitReflectiveIR* get_instance() override
    {
        auto ptr = new m5::unit::UnitReflectiveIR();
        if (ptr) {
            auto cfg           = ptr->config();
            cfg.start_periodic = GetParam().start_periodic;
            cfg.interval_ms    = GetParam().interval_ms;
            ptr->config(cfg);
        }
        return ptr;
    }
};

INSTANTIATE_TEST_SUITE_P(ConfigValues, TestReflectiveIRBeginConfig,
                         ::testing::Values(BeginConfigParams{UnitReflectiveIR::config_t{}.start_periodic,
                                                             UnitReflectiveIR::config_t{}.interval_ms},
                                           BeginConfigParams{true, 30}, BeginConfigParams{false, 50}));

TEST_P(TestReflectiveIRBeginConfig, BeginAppliesConfig)
{
    SCOPED_TRACE(ustr);
    const auto& p = GetParam();

    EXPECT_EQ(unit->inPeriodic(), p.start_periodic);
    if (p.start_periodic) {
        EXPECT_EQ(unit->interval(), p.interval_ms);

        auto result = collect_periodic_measurements(unit.get(), 3);
        EXPECT_FALSE(result.timed_out);
        EXPECT_EQ(result.update_count, 3U);
        EXPECT_GE(result.median(), lower_bound(result.expected_interval));
        EXPECT_LE(result.median(), upper_bound(result.expected_interval));
        EXPECT_TRUE(unit->stopPeriodicMeasurement());
    }
}

TEST_F(TestReflectiveIR, BeginAgain)
{
    SCOPED_TRACE(ustr);

    // begin() again while running (e.g. after config()) restarts with the new settings and drops the old samples
    // (the fixture has already started periodic measurement, and starting twice fails)
    EXPECT_TRUE(unit->stopPeriodicMeasurement());
    EXPECT_TRUE(unit->startPeriodicMeasurement(30));
    auto r = collect_periodic_measurements(unit.get(), 2);
    EXPECT_FALSE(r.timed_out);
    EXPECT_FALSE(unit->empty());

    auto cfg           = unit->config();
    cfg.start_periodic = true;
    cfg.interval_ms    = 50;
    unit->config(cfg);
    EXPECT_TRUE(unit->begin());
    EXPECT_TRUE(unit->inPeriodic());
    EXPECT_EQ(unit->interval(), 50U);
    EXPECT_TRUE(unit->empty());
    EXPECT_FALSE(unit->updated());

    // begin() while running without start_periodic stops it
    r = collect_periodic_measurements(unit.get(), 2);
    EXPECT_FALSE(r.timed_out);
    cfg.start_periodic = false;
    unit->config(cfg);
    EXPECT_TRUE(unit->begin());
    EXPECT_FALSE(unit->inPeriodic());
    EXPECT_TRUE(unit->empty());

    // The samples are dropped also when begin() is called after stopping
    EXPECT_TRUE(unit->startPeriodicMeasurement(30));
    r = collect_periodic_measurements(unit.get(), 2);
    EXPECT_FALSE(r.timed_out);
    EXPECT_TRUE(unit->stopPeriodicMeasurement());
    EXPECT_TRUE(unit->begin());
    EXPECT_TRUE(unit->empty());
}

TEST_F(TestReflectiveIR, Periodic)
{
    SCOPED_TRACE(ustr);
    EXPECT_TRUE(unit->inPeriodic());

    auto result = collect_periodic_measurements(unit.get(), 5);
    EXPECT_FALSE(result.timed_out);
    EXPECT_EQ(result.update_count, 5U);
    EXPECT_GE(result.median(), lower_bound(result.expected_interval));
    EXPECT_LE(result.median(), upper_bound(result.expected_interval));

    EXPECT_FALSE(unit->empty());
    EXPECT_LE(unit->analog(), ADC_MAX);
}

TEST_F(TestReflectiveIR, ReadMeasurement)
{
    SCOPED_TRACE(ustr);

    reflective_ir::Data d{};
    EXPECT_TRUE(unit->readMeasurement(d));
    EXPECT_LE(d.analog_raw, ADC_MAX);
}

TEST_F(TestReflectiveIR, StartTwiceFails)
{
    SCOPED_TRACE(ustr);
    EXPECT_TRUE(unit->inPeriodic());
    EXPECT_FALSE(unit->startPeriodicMeasurement());
    EXPECT_TRUE(unit->inPeriodic());
}

TEST_F(TestReflectiveIR, ReadMeasurementDoesNotPush)
{
    SCOPED_TRACE(ustr);
    EXPECT_TRUE(unit->stopPeriodicMeasurement());

    const auto before = unit->available();
    reflective_ir::Data d{};
    EXPECT_TRUE(unit->readMeasurement(d));
    EXPECT_EQ(unit->available(), before);
}

TEST_F(TestReflectiveIR, EdgeFlagsClearWithoutChange)
{
    SCOPED_TRACE(ustr);

    unit->update(true);
    const bool before{unit->isDetected()};
    unit->update(true);
    EXPECT_TRUE(unit->updated());
    if (unit->isDetected() == before) {
        EXPECT_FALSE(unit->wasDetected());
        EXPECT_FALSE(unit->wasReleased());
    } else {
        // The state changed between the two reads; exactly one edge flag must follow it.
        EXPECT_EQ(unit->wasDetected(), unit->isDetected());
        EXPECT_EQ(unit->wasReleased(), !unit->isDetected());
    }
}

// Edge flags must not depend on the periodic buffer: consuming data (discard) while an object stays
// detected must not report a new detection on every update.
// Requires a target: hold an object 1-3 cm in front of the sensor (the red LED on the unit lights).
TEST_F(TestReflectiveIR, EdgeFlagsSurviveDiscardWithTarget)
{
    SCOPED_TRACE(ustr);

    const auto start_at = m5::utility::millis();
    M5_LOGI("Hold an object %u-%u cm in front of the sensor", static_cast<unsigned>(TARGET_DISTANCE_CM_MIN),
            static_cast<unsigned>(TARGET_DISTANCE_CM_MAX));
    while (!unit->isDetected() && !m5::utility::hasElapsed(start_at, TARGET_WAIT_MS)) {
        unit->update(true);
        m5::utility::delay(50);
    }
    if (!unit->isDetected()) {
        ADD_FAILURE() << "No target? Hold an object " << TARGET_DISTANCE_CM_MIN << "-" << TARGET_DISTANCE_CM_MAX
                      << " cm in front of the sensor (the red LED on the unit lights) within "
                      << (TARGET_WAIT_MS / 1000U) << " s";
        return;
    }

    uint32_t extra_detections{};
    for (int i = 0; i < 5; ++i) {
        unit->discard();
        unit->update(true);
        if (unit->isDetected() && unit->wasDetected()) {
            ++extra_detections;
        }
        m5::utility::delay(50);
    }
    EXPECT_EQ(extra_detections, 0U);
}

TEST_F(TestReflectiveIR, NoUpdateWhenStopped)
{
    SCOPED_TRACE(ustr);
    EXPECT_TRUE(unit->stopPeriodicMeasurement());

    unit->update(true);
    EXPECT_FALSE(unit->updated());
    EXPECT_FALSE(unit->wasDetected());
    EXPECT_FALSE(unit->wasReleased());
}
