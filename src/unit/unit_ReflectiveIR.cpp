/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*!
  @file unit_ReflectiveIR.cpp
  @brief UnitReflectiveIR (SKU:U175) for M5UnitUnified
*/
#include "unit_ReflectiveIR.hpp"
#include <M5Utility.hpp>

using namespace m5::utility::mmh3;
using namespace m5::unit::types;
using namespace m5::unit::reflective_ir;

namespace m5 {
namespace unit {

const char UnitReflectiveIR::name[] = "UnitReflectiveIR";
const types::uid_t UnitReflectiveIR::uid{"UnitReflectiveIR"_mmh3};
const types::attr_t UnitReflectiveIR::attr{attribute::AccessGPIO};

bool UnitReflectiveIR::begin()
{
    // begin() may be called again (e.g. after config()): stop the running measurement and drop the samples of
    // the previous begin
    if (inPeriodic() && !stop_periodic_measurement()) {
        M5_LIB_LOGE("Failed to stop periodic measurement");
        return false;
    }
    _data->clear();
    _updated = false;

    auto ssize{stored_size()};
    assert(ssize && "stored_size must be greater than zero");
    if (ssize != _data->capacity()) {
        _data.reset(new m5::container::CircularBuffer<reflective_ir::Data>(ssize));
        if (!_data) {
            M5_LIB_LOGE("Failed to allocate");
            return false;
        }
    }

    auto ad{adapter()};
    if (!ad) {
        M5_LIB_LOGE("Adapter is null");
        return false;
    }

    // RX receives the phototransistor analog voltage; TX receives the open-collector comparator output.
    if (!pinModeRX(gpio::Mode::Analog)) {
        M5_LIB_LOGE("Failed to set RX to Analog");
        return false;
    }
    if (!pinModeTX(gpio::Mode::InputPullup)) {
        M5_LIB_LOGE("Failed to set TX to InputPullup");
        return false;
    }

    _prev_detected = false;
    _was_detected  = false;
    _was_released  = false;

    return _cfg.start_periodic ? start_periodic_measurement(_cfg.interval_ms) : true;
}

void UnitReflectiveIR::update(const bool force)
{
    _updated      = false;
    _was_detected = false;
    _was_released = false;
    if (inPeriodic()) {
        const elapsed_time_t at{m5::utility::millis()};
        if (force || !_latest || (at - _latest) >= _interval) {
            reflective_ir::Data d{};
            if (read_measurement(d)) {
                _updated = true;
                _latest  = at;
                _data->push_back(d);
                // Compare with the state kept outside the buffer, so consuming data (discard/flush) does not
                // affect the edge flags
                _was_detected  = !_prev_detected && d.detected;
                _was_released  = _prev_detected && !d.detected;
                _prev_detected = d.detected;
            }
        }
    }
}

bool UnitReflectiveIR::readMeasurement(reflective_ir::Data& data)
{
    return read_measurement(data);
}

bool UnitReflectiveIR::start_periodic_measurement()
{
    return start_periodic_measurement(_cfg.interval_ms);
}

bool UnitReflectiveIR::start_periodic_measurement(const uint32_t interval_ms)
{
    if (inPeriodic()) {
        M5_LIB_LOGD("Already running");
        return false;
    }
    _interval = interval_ms;
    _periodic = true;
    _latest   = m5::utility::millis();
    return true;
}

bool UnitReflectiveIR::stop_periodic_measurement()
{
    _periodic = false;
    return true;
}

bool UnitReflectiveIR::read_measurement(reflective_ir::Data& data)
{
    uint16_t a{};
    bool level{};
    if (!readAnalogRX(a)) {
        return false;
    }
    if (!readDigitalTX(level)) {
        return false;
    }
    data.analog_raw = a;
    data.detected   = !level;  // Active LOW: LOW = detected
    return true;
}

}  // namespace unit
}  // namespace m5
