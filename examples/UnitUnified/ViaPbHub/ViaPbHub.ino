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
*/
#include "main/ViaPbHub.cpp"
