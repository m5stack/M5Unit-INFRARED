/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*!
  @file auto_detect_codec.hpp
  @brief Auto-detecting multi-protocol IR codec
*/
#ifndef M5_UNIT_INFRARED_IR_AUTO_DETECT_CODEC_HPP
#define M5_UNIT_INFRARED_IR_AUTO_DETECT_CODEC_HPP

#include "nec_codec.hpp"
#include "sirc_codec.hpp"
#include "rc5_codec.hpp"
#include "rc6_codec.hpp"
#include "panasonic_codec.hpp"
#include "mitsubishi_codec.hpp"
#include <memory>

namespace m5 {
namespace unit {
namespace ir {

/*!
  @class AutoDetectCodec
  @brief Auto-detecting multi-protocol IR decoder
  @details Tries multiple IR protocols in order during decode().
  Detection priority:
  1. NEC         — 9 ms leader mark
  2. Panasonic   — 3.5 ms leader mark
  3. RC6         — 2.67 ms leader mark
  4. SIRC        — 2.4 ms leader mark
  5. Mitsubishi  — no leader, short 300us bit mark
  6. RC5         — no leader, ~889us Manchester half-bit

  For encode() and the transmit settings (carrier frequency / duty, frames per keypress, inter-frame gap),
  delegates to the codec matching the last successfully decoded protocol, defaulting to NEC.
 */
class AutoDetectCodec : public IRCodec {
public:
    //! @brief Constructor
    AutoDetectCodec() : IRCodec(CodecType::Unknown)
    {
    }

    /*!
      @brief Encode using the last detected protocol's codec (default: NEC)
      @param address Device address for the target protocol
      @param command Command code for the target protocol
      @param repeat  True to emit the repeat frame (only NEC has a dedicated one)
      @return Encoded RMT items
     */
    item_container_type encode(uint16_t address, uint16_t command, bool repeat) override
    {
        return last_codec().encode(address, command, repeat);
    }

    /*!
      @brief Try decoding with each protocol codec in priority order
      @param items RMT items from receiver
      @param num   Number of items
      @param[out] result Populated when a protocol matches
      @return True on successful decode
     */
    bool decode(const gpio::m5_rmt_item_t* items, uint32_t num, DecodeResult& result) override;

    /*!
      @brief Carrier frequency of the last detected protocol
      @return Frequency in Hz (default NEC: 38 kHz)
     */
    uint32_t carrierFrequencyHz() const override
    {
        return last_codec().carrierFrequencyHz();
    }

    /*!
      @brief Carrier duty cycle of the last detected protocol
      @return Duty cycle (0.0 - 1.0)
     */
    float carrierDuty() const override
    {
        return last_codec().carrierDuty();
    }

    /*!
      @brief Number of frames per keypress for the last detected protocol
      @return Frame count (e.g. Sony SIRC = 3, Mitsubishi = 2, NEC = 1)
     */
    uint8_t minFrames() const override
    {
        return last_codec().minFrames();
    }

    /*!
      @brief Inter-frame gap of the last detected protocol
      @return Gap in microseconds (0 for single-frame protocols)
     */
    uint16_t frameGapUs() const override
    {
        return last_codec().frameGapUs();
    }

    ///@name Access individual codecs
    ///@{
    //! @brief Get NEC codec instance
    //! @return Reference to the built-in NEC codec
    NecCodec& nec()
    {
        return _nec;
    }
    //! @brief Get Sony SIRC codec instance
    //! @return Reference to the built-in Sony SIRC codec
    SircCodec& sirc()
    {
        return _sirc;
    }
    //! @brief Get Philips RC5 codec instance
    //! @return Reference to the built-in Philips RC5 codec
    Rc5Codec& rc5()
    {
        return _rc5;
    }
    //! @brief Get Philips RC6 codec instance
    //! @return Reference to the built-in Philips RC6 codec
    Rc6Codec& rc6()
    {
        return _rc6;
    }
    //! @brief Get Panasonic / Kaseikyo codec instance
    //! @return Reference to the built-in Panasonic / Kaseikyo codec
    PanasonicCodec& panasonic()
    {
        return _panasonic;
    }
    //! @brief Get Mitsubishi codec instance
    //! @return Reference to the built-in Mitsubishi codec
    MitsubishiCodec& mitsubishi()
    {
        return _mitsubishi;
    }
    ///@}

    /*!
      @brief Get the codec that last successfully decoded
      @return Pointer to the active codec, never null (NecCodec on startup)
     */
    IRCodec* lastCodec()
    {
        return &last_codec();
    }

private:
    IRCodec& last_codec();
    const IRCodec& last_codec() const;

    NecCodec _nec{};
    SircCodec _sirc{};
    Rc5Codec _rc5{};
    Rc6Codec _rc6{};
    PanasonicCodec _panasonic{};
    MitsubishiCodec _mitsubishi{};
    // Protocol type instead of a pointer, so the defaulted copy / move keep referring to this object's codecs
    CodecType _last_type{CodecType::NEC};
};

}  // namespace ir
}  // namespace unit
}  // namespace m5
#endif
