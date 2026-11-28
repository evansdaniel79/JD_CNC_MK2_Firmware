/**
 * JD CNC MK2 - ESC spindle
 *
 * Drives a brushless spindle (RC/BLHeli ESC) from a servo port:
 *  - Sends the idle pulse at boot so the ESC arms itself automatically.
 *  - Every speed change is a smooth, rate-limited ramp (non-blocking).
 *  - Speed is a percentage: 0% = stopped, 100% = full throttle.
 *
 * Used by M3/M5 (see esc_spindle.cpp), M280 on the ESC servo, and the LCD Spindle menu.
 */
#pragma once

#include "../inc/MarlinConfig.h"

#if ENABLED(ESC_SPINDLE)

#include <stdint.h>
#include "esc_ramp.h"

class EscSpindle {
public:
  static uint8_t menu_percent;      // Value shown/edited in the LCD menu
  static uint8_t last_run_percent;  // Last non-zero speed, used by M3 without S

  static void init();               // Boot: start idle pulses and begin the arm timer
  static void arm();                // Drop to idle immediately and re-run the arm timer
  static void tick();               // Call from idle(): arm timer and ramp stepping

  static bool set_percent(const uint8_t pct);     // 0..100, ramped. False if refused (not armed)
  static bool set_target_us(const uint16_t us);   // Raw pulse width, ramped. False if refused

  static void wait_armed();         // Block (running idle) until armed, with timeout
  static void wait_until_settled(); // Block (running idle) until the ramp reaches its target

  static void stop() { set_percent(0); }  // Graceful stop (ramps down)
  static void kill();               // Immediate idle pulse, for kill()/M112

  static bool is_armed()      { return armed; }
  static uint16_t current_us() { return cur_us; }
  static uint16_t target_us()  { return tgt_us; }
  static uint8_t current_percent() { return esc_us_to_percent(cur_us, ESC_IDLE_US, ESC_START_US, ESC_MAX_US); }

private:
  static bool initialized, armed;
  static uint16_t cur_us, tgt_us;
  static millis_t arm_end_ms, last_step_ms;
  static void write_us(const uint16_t us);
};

extern EscSpindle esc;

#endif // ESC_SPINDLE
