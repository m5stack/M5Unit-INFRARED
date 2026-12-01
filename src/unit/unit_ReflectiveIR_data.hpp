/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*!
  @file unit_ReflectiveIR_data.hpp
  @brief UnitReflectiveIR (SKU:U175) data types (default values and Data struct)
*/
#ifndef M5_UNIT_INFRARED_UNIT_REFLECTIVE_IR_DATA_HPP
#define M5_UNIT_INFRARED_UNIT_REFLECTIVE_IR_DATA_HPP

#include <cstdint>

namespace m5 {
namespace unit {

/*!
  @namespace reflective_ir
  @brief For UnitReflectiveIR (U175)
 */
namespace reflective_ir {

///@name Default values
///@{
constexpr uint32_t DEFAULT_INTERVAL_MS{50};  //!< Default sampling interval (ms)
///@}

/*!
  @struct Data
  @brief Measurement data group
 */
struct Data {
    //! Raw ADC value of the phototransistor voltage (lower is closer / more reflective)
    uint16_t analog_raw{};
    //! Comparator output converted to detection state (true if the reflection exceeds the trimpot threshold)
    bool detected{};
};

}  // namespace reflective_ir
}  // namespace unit
}  // namespace m5
#endif
