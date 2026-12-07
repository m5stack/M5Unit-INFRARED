/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*!
  @file unit_STHS34PF80_data.hpp
  @brief STHS34PF80 measurement data type
*/
#ifndef M5_UNIT_INFRARED_UNIT_STHS34PF80_DATA_HPP
#define M5_UNIT_INFRARED_UNIT_STHS34PF80_DATA_HPP

#include <array>
#include <cstdint>
#include <limits>  // NaN

namespace m5 {
namespace unit {
namespace sths34pf80 {

/*!
  @struct Data
  @brief Measurement data group
 */
struct Data {
    static constexpr uint8_t PRES_FLAG{0x04};        //!< Presence detection flag (bit in raw[12])
    static constexpr uint8_t MOT_FLAG{0x02};         //!< Motion detection flag (bit in raw[12])
    static constexpr uint8_t TAMB_SHOCK_FLAG{0x01};  //!< Ambient temperature shock flag (bit in raw[12])

    /*!
      @brief Raw data
      |From|To|Description|
      |---|---|---|
      |0|1|TOBJECT|
      |2|3|TAMBIENT|
      |4|5|TOBJ_COMP (Disabled if wide mode)|
      |6|7|TPRESENCE|
      |8|9|TMOTION|
      |10|11|TAMB_SHOCK|
      |12|12|Detection flags|
    */
    std::array<uint8_t, 13> raw{};
    uint16_t sensitivity{};  //!< Sensitivity value (NOT RAW)

    //! @brief TOBJECT raw value
    //! @return Raw TOBJECT value
    inline int16_t object() const
    {
        return static_cast<int16_t>((raw[1] << 8) | raw[0]);
    }
    //! @brief Object temperature (degrees Celsius)
    //! @return Temperature in degrees Celsius, or NaN if sensitivity is 0
    inline float objectTemperature() const
    {
        return sensitivity ? object() / static_cast<float>(sensitivity) : std::numeric_limits<float>::quiet_NaN();
    }
    //! @brief TAMBIENT raw value
    //! @return Raw TAMBIENT value
    inline int16_t ambient() const
    {
        return static_cast<int16_t>((raw[3] << 8) | raw[2]);
    }
    //! @brief Ambient temperature (degrees Celsius)
    //! @return Temperature in degrees Celsius, or NaN if sensitivity is 0
    inline float ambientTemperature() const
    {
        // Zero sensitivity means the data is invalid, so return NaN like the other temperatures
        return sensitivity ? ambient() / 100.f /* 100 LSB/degC (datasheet TAMBIENT_L/H) */
                           : std::numeric_limits<float>::quiet_NaN();
    }
    //! @brief TOBJ_COMP raw value (Disabled if wide mode)
    //! @return Raw TOBJ_COMP value
    inline int16_t compensated_object() const
    {
        return static_cast<int16_t>((raw[5] << 8) | raw[4]);
    }
    //! @brief Compensated object temperature (degrees Celsius)
    //! @return Temperature in degrees Celsius, or NaN if sensitivity is 0
    inline float compensatedObjectTemperature() const
    {
        return sensitivity ? compensated_object() / static_cast<float>(sensitivity)
                           : std::numeric_limits<float>::quiet_NaN();
    }
    //! @brief TPRESENCE raw value
    //! @return Raw TPRESENCE value
    inline int16_t presence() const
    {
        return static_cast<int16_t>((raw[7] << 8) | raw[6]);
    }
    //! @brief TMOTION raw value
    //! @return Raw TMOTION value
    inline int16_t motion() const
    {
        return static_cast<int16_t>((raw[9] << 8) | raw[8]);
    }
    //! @brief TAMB_SHOCK raw value
    //! @return Raw TAMB_SHOCK value
    inline int16_t ambient_shock() const
    {
        return static_cast<int16_t>((raw[11] << 8) | raw[10]);
    }
    //! @brief Presence detection flag
    //! @return True if presence is detected
    inline bool isPresence() const
    {
        return raw[12] & PRES_FLAG;
    }
    //! @brief Motion detection flag
    //! @return True if motion is detected
    inline bool isMotion() const
    {
        return raw[12] & MOT_FLAG;
    }
    //! @brief Ambient shock detection flag
    //! @return True if ambient shock is detected
    inline bool isAmbientShock() const
    {
        return raw[12] & TAMB_SHOCK_FLAG;
    }
};

}  // namespace sths34pf80
}  // namespace unit
}  // namespace m5
#endif
