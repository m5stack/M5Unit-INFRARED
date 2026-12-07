/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*!
  @file unit_ReflectiveIR.hpp
  @brief UnitReflectiveIR (SKU:U175) for M5UnitUnified
*/
#ifndef M5_UNIT_INFRARED_UNIT_REFLECTIVE_IR_HPP
#define M5_UNIT_INFRARED_UNIT_REFLECTIVE_IR_HPP

#include <cstdint>
#include <memory>  // std::unique_ptr

#include <M5UnitComponent.hpp>
#include <m5_utility/container/circular_buffer.hpp>

#include "unit_ReflectiveIR_data.hpp"

namespace m5 {
namespace unit {

/*!
  @class m5::unit::UnitReflectiveIR
  @brief Reflective infrared sensor unit (U175)
  @details An IR LED and a phototransistor face the same direction; the phototransistor voltage drops as more
  IR light is reflected back by a nearby object. An LM393 comparator compares this voltage with a threshold set
  by the on-board trimpot and drives the digital output.
  - Analog output (RX pin): phototransistor voltage, lower when an object is closer / more reflective
  - Digital output (TX pin): active LOW (LOW and red LED on when the analog voltage is below the threshold)

  The digital output is converted so that isDetected() returns true when the object is detected.
*/
class UnitReflectiveIR : public Component, public PeriodicMeasurementAdapter<UnitReflectiveIR, reflective_ir::Data> {
    M5_UNIT_COMPONENT_HPP_BUILDER(UnitReflectiveIR, 0x00);

public:
    /*!
      @struct config_t
      @brief Settings for begin
     */
    struct config_t {
        //! Start periodic measurement on begin?
        bool start_periodic{true};
        //! Sampling interval in milliseconds (default reflective_ir::DEFAULT_INTERVAL_MS)
        uint32_t interval_ms{reflective_ir::DEFAULT_INTERVAL_MS};
    };

    /*! @brief Constructor
        @param addr Placeholder (GPIO unit; address is ignored) */
    explicit UnitReflectiveIR(const uint8_t addr = DEFAULT_ADDRESS)
        : Component(addr), _data{new m5::container::CircularBuffer<reflective_ir::Data>(1)}
    {
        auto ccfg        = component_config();
        ccfg.stored_size = 1;
        component_config(ccfg);
    }
    /*! @brief Destructor */
    virtual ~UnitReflectiveIR()
    {
    }

    //! @brief Begin the unit (configures RX as analog input, TX as digital input with pull-up)
    //! @return True if successful
    virtual bool begin() override;
    //! @brief Update the unit
    //! @param force If true, force a read regardless of the interval
    //! @note Reads only while periodic measurement is running
    virtual void update(const bool force = false) override;

    ///@name Settings for begin
    ///@{
    //! @brief Get the configuration
    //! @return Current configuration
    inline config_t config() const
    {
        return _cfg;
    }
    //! @brief Set the configuration
    //! @param cfg Configuration to apply on the next begin()
    inline void config(const config_t& cfg)
    {
        _cfg = cfg;
    }
    ///@}

    ///@name Measurement data by periodic
    ///@{
    //! @brief Latest analog raw value
    //! @return Raw ADC value (0 if no data). Lower values mean the object is closer / more reflective
    //! @note Raw ADC is chip-generation dependent: the effective measurement range (ATTEN3) is 150-2450 mV on
    //!       ESP32 classic, 0-2900 mV on ESP32-S3 and 0-3300 mV on ESP32-C6/H2/P4 (ADC Calibration Results table
    //!       of each datasheet), so readings near full scale differ between chips. ESP32-S3 is also non-linear
    //!       above ~2750 mV (Espressif measurement, not in the datasheet:
    //!       https://developer.espressif.com/blog/2025/08/adc-performance/).
    inline uint16_t analog() const
    {
        return !empty() ? latest().analog_raw : 0;
    }
    //! @brief Latest detection state
    //! @return True if an object is detected (digital output is LOW). False if no data
    //! @note The detection distance is set by the on-board trimpot.
    //!       If the unit is not connected directly, the pulled-up TX pin reads HIGH, so this returns false.
    //!       Via PbHub the pull-up is not applied, so the value is undefined when the unit is not connected.
    inline bool isDetected() const
    {
        return !empty() ? latest().detected : false;
    }
    //! @brief Detection started
    //! @return True only on the update() call that read a sample which changed the state from not detected to
    //! detected (cleared on every update() call)
    inline bool wasDetected() const
    {
        return _was_detected;
    }
    //! @brief Detection ended
    //! @return True only on the update() call that read a sample which changed the state from detected to not
    //! detected (cleared on every update() call)
    inline bool wasReleased() const
    {
        return _was_released;
    }
    ///@}

    ///@name Periodic measurement
    ///@{
    /*! @brief Start periodic measurement in the current settings
        @return True if successful */
    inline bool startPeriodicMeasurement()
    {
        return PeriodicMeasurementAdapter<UnitReflectiveIR, reflective_ir::Data>::startPeriodicMeasurement();
    }
    /*!
      @brief Start periodic measurement
      @param interval_ms Sampling interval in milliseconds
      @return True if successful
     */
    inline bool startPeriodicMeasurement(const uint32_t interval_ms)
    {
        return PeriodicMeasurementAdapter<UnitReflectiveIR, reflective_ir::Data>::startPeriodicMeasurement(interval_ms);
    }
    /*! @brief Stop periodic measurement
        @return True if successful */
    inline bool stopPeriodicMeasurement()
    {
        return PeriodicMeasurementAdapter<UnitReflectiveIR, reflective_ir::Data>::stopPeriodicMeasurement();
    }
    ///@}

    ///@name Single shot measurement
    ///@{
    /*!
      @brief Read the analog and digital outputs once
      @param[out] data Measurement data
      @return True if successful
      @note The result is not stored in the periodic measurement buffer
     */
    bool readMeasurement(reflective_ir::Data& data);
    ///@}

protected:
    bool start_periodic_measurement();
    bool start_periodic_measurement(const uint32_t interval_ms);
    bool stop_periodic_measurement();

    bool read_measurement(reflective_ir::Data& data);

    M5_UNIT_COMPONENT_PERIODIC_MEASUREMENT_ADAPTER_HPP_BUILDER(UnitReflectiveIR, reflective_ir::Data);

protected:
    std::unique_ptr<m5::container::CircularBuffer<reflective_ir::Data>> _data{};
    config_t _cfg{};
    bool _prev_detected{};
    bool _was_detected{};
    bool _was_released{};
};

}  // namespace unit
}  // namespace m5
#endif
