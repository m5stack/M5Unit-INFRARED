/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
/*
  Example using M5UnitUnified for UnitIR (U002)
  Receives IR remote signals and prints decoded protocol/address/command to Serial.
*/

// *************************************************************
// Uncomment to use the board's built-in IR instead of Unit IR (U002)
// *************************************************************
#if !defined(USING_BUILTIN_IR)
// For built-in IR of the board (StickS3 / AtomS3 / NanoC6 ...)
// #define USING_BUILTIN_IR
#endif

#include "main/PlotToSerial.cpp"
