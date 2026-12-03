/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*
  Tests for the STHS34PF80 data type: raw byte conversions (no hardware).
  Placed directly under test/, so they run on the host (test_native) and on the boards (test_<Unit>_<Board>)
*/
#include <gtest/gtest.h>
#include <unit/unit_STHS34PF80_data.hpp>
#include <cmath>

using m5::unit::sths34pf80::Data;

TEST(STHS34PF80Data, RawConversion)
{
    Data d{};
    d.sensitivity = 2048;

    // TOBJECT (raw[0:1]) - positive
    d.raw[0] = 0x00;
    d.raw[1] = 0x04;  // 0x0400 = 1024
    EXPECT_EQ(d.object(), 1024);
    EXPECT_FLOAT_EQ(d.objectTemperature(), 1024.0f / 2048.0f);

    // TOBJECT - negative
    d.raw[0] = 0x00;
    d.raw[1] = 0xFC;  // 0xFC00 = -1024 (signed)
    EXPECT_EQ(d.object(), -1024);
    EXPECT_FLOAT_EQ(d.objectTemperature(), -1024.0f / 2048.0f);

    // TAMBIENT (raw[2:3])
    d.raw[2] = 0xE8;
    d.raw[3] = 0x03;  // 0x03E8 = 1000
    EXPECT_EQ(d.ambient(), 1000);
    EXPECT_FLOAT_EQ(d.ambientTemperature(), 1000.0f / 100.0f);  // Fixed divisor 100

    // TOBJ_COMP (raw[4:5])
    d.raw[4] = 0x00;
    d.raw[5] = 0x02;  // 0x0200 = 512
    EXPECT_EQ(d.compensated_object(), 512);
    EXPECT_FLOAT_EQ(d.compensatedObjectTemperature(), 512.0f / 2048.0f);

    // TPRESENCE (raw[6:7])
    d.raw[6] = 0xD2;
    d.raw[7] = 0x04;  // 0x04D2 = 1234
    EXPECT_EQ(d.presence(), 1234);

    // TPRESENCE - negative
    d.raw[6] = 0x2E;
    d.raw[7] = 0xFB;  // 0xFB2E = -1234 (signed)
    EXPECT_EQ(d.presence(), -1234);

    // TMOTION (raw[8:9])
    d.raw[8] = 0x39;
    d.raw[9] = 0x05;  // 0x0539 = 1337
    EXPECT_EQ(d.motion(), 1337);

    // TAMB_SHOCK (raw[10:11])
    d.raw[10] = 0x2A;
    d.raw[11] = 0x00;  // 0x002A = 42
    EXPECT_EQ(d.ambient_shock(), 42);

    // Detection flags (raw[12])
    d.raw[12] = 0x00;
    EXPECT_FALSE(d.isPresence());
    EXPECT_FALSE(d.isMotion());
    EXPECT_FALSE(d.isAmbientShock());

    d.raw[12] = Data::PRES_FLAG;
    EXPECT_TRUE(d.isPresence());
    EXPECT_FALSE(d.isMotion());
    EXPECT_FALSE(d.isAmbientShock());

    d.raw[12] = Data::MOT_FLAG;
    EXPECT_FALSE(d.isPresence());
    EXPECT_TRUE(d.isMotion());
    EXPECT_FALSE(d.isAmbientShock());

    d.raw[12] = Data::TAMB_SHOCK_FLAG;
    EXPECT_FALSE(d.isPresence());
    EXPECT_FALSE(d.isMotion());
    EXPECT_TRUE(d.isAmbientShock());

    d.raw[12] = Data::PRES_FLAG | Data::MOT_FLAG | Data::TAMB_SHOCK_FLAG;
    EXPECT_TRUE(d.isPresence());
    EXPECT_TRUE(d.isMotion());
    EXPECT_TRUE(d.isAmbientShock());
}

// Zero sensitivity produces NaN
TEST(STHS34PF80Data, ZeroSensitivity)
{
    Data d{};
    d.sensitivity = 0;

    d.raw[0] = 0x00;
    d.raw[1] = 0x04;
    d.raw[2] = 0xE8;
    d.raw[3] = 0x03;
    d.raw[4] = 0x00;
    d.raw[5] = 0x02;

    EXPECT_FALSE(std::isfinite(d.objectTemperature()));
    EXPECT_FALSE(std::isfinite(d.ambientTemperature()));
    EXPECT_FALSE(std::isfinite(d.compensatedObjectTemperature()));

    // Raw values should still be readable
    EXPECT_EQ(d.object(), 1024);
    EXPECT_EQ(d.ambient(), 1000);
    EXPECT_EQ(d.compensated_object(), 512);
}
