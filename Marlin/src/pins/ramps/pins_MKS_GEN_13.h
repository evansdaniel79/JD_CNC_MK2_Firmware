/**
 * Marlin 3D Printer Firmware
 * MKS GEN v1.3 / v1.4 Pin Assignments
 */

#pragma once

#if HOTENDS > 2 || E_STEPPERS > 2
#error "MKS GEN 1.3/1.4 supports up to 2 hotends / E steppers."
#endif

#define BOARD_INFO_NAME "MKS GEN >= v1.3"

//
// Heaters / Fans
//
#define MOSFET_B_PIN                           7
#define FAN0_PIN                               9

//
// PSU / SERVO
//
#if ENABLED(PSU_CONTROL)
#define SERVO3_PIN                          -1
#define PS_ON_PIN                            4
#endif

// #define SERVO0_PIN 5   // ESC signal wire on D5


#include "pins_RAMPS.h"

#undef EXP2_08_PIN
#define EXP2_08_PIN                           -1  // RESET

//
// LCD / Controller
//
#if ANY(VIKI2, miniVIKI)
#undef SD_DETECT_PIN
#undef BTN_EN1
#undef BTN_EN2
#undef BTN_ENC
#undef DOGLCD_A0
#undef DOGLCD_CS
#undef BEEPER_PIN
#undef KILL_PIN
#undef STAT_LED_RED_PIN
#undef STAT_LED_BLUE_PIN

// SD card detect
#define SD_DETECT_PIN              EXP2_07_PIN
// Encoder
#define BTN_EN1                    EXP1_02_PIN
#define BTN_EN2                    EXP1_01_PIN
#define BTN_ENC                    EXP2_03_PIN
// LCD control
#define DOGLCD_A0                  EXP1_07_PIN
#define DOGLCD_CS                  EXP1_08_PIN

// Kill and buzzer
#define KILL_PIN                   EXP1_05_PIN
#define BEEPER_PIN                 EXP1_06_PIN
#define STAT_LED_RED_PIN           EXP1_04_PIN
#define STAT_LED_BLUE_PIN          EXP1_03_PIN
#endif
