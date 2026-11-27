/**
 * JD CNC MK2 - ESC spindle
 *
 * See esc_spindle.h. Also provides the M3/M4/M5 G-code handlers, since this
 * machine has no laser/PWM spindle and uses the ESC through a servo port.
 *
 *   M3 [S<0-100>] [U<µs>]  Spindle on, ramped. S = percent. U = raw pulse width (µs).
 *                          Without S or U, uses the last non-zero speed (or ESC_DEFAULT_PERCENT).
 *   M4                     Same as M3 (the ESC only runs one direction).
 *   M5                     Spindle off, ramped.
 */

#include "../inc/MarlinConfig.h"

#if ENABLED(ESC_SPINDLE)

#include "esc_spindle.h"
#include "esc_ramp.h"

#include "../module/servo.h"
#include "../module/planner.h"
#include "../gcode/gcode.h"
#include "../MarlinCore.h"

static_assert(ESC_SERVO_NR < NUM_SERVOS, "ESC_SERVO_NR must be lower than NUM_SERVOS.");
static_assert(ESC_IDLE_US < ESC_START_US && ESC_START_US < ESC_MAX_US, "Need ESC_IDLE_US < ESC_START_US < ESC_MAX_US.");

EscSpindle esc;

bool EscSpindle::initialized = false,
     EscSpindle::armed = false;
uint16_t EscSpindle::cur_us = ESC_IDLE_US,
         EscSpindle::tgt_us = ESC_IDLE_US;
millis_t EscSpindle::arm_end_ms = 0,
         EscSpindle::last_step_ms = 0;
uint8_t EscSpindle::menu_percent = 0,
        EscSpindle::last_run_percent = ESC_DEFAULT_PERCENT;

void EscSpindle::write_us(const uint16_t us) {
  servo[ESC_SERVO_NR].writeMicroseconds(us);
}

void EscSpindle::init() {
  cur_us = tgt_us = ESC_IDLE_US;
  armed = false;
  menu_percent = 0;
  write_us(ESC_IDLE_US);              // Set the pulse BEFORE attaching so the very first pulse is idle
  servo[ESC_SERVO_NR].attach(0);      // Pin was already set up by servo_init()
  arm_end_ms = last_step_ms = millis() + ESC_ARM_TIME_MS;
  initialized = true;
}

void EscSpindle::arm() {
  cur_us = tgt_us = ESC_IDLE_US;
  armed = false;
  menu_percent = 0;
  write_us(ESC_IDLE_US);
  servo[ESC_SERVO_NR].attach(0);      // Harmless if already attached; recovers after M280 S-1
  arm_end_ms = last_step_ms = millis() + ESC_ARM_TIME_MS;
  initialized = true;
  SERIAL_ECHO_MSG("ESC arming");
}

void EscSpindle::tick() {
  if (!initialized) return;
  const millis_t ms = millis();

  if (!armed) {
    if (ELAPSED(ms, arm_end_ms)) {
      armed = true;
      last_step_ms = ms;
      SERIAL_ECHO_MSG("ESC armed");
    }
    return;
  }

  if (cur_us == tgt_us) { last_step_ms = ms; return; }

  const millis_t dt = ms - last_step_ms;
  if (dt < ESC_TICK_MS) return;
  last_step_ms = ms;
  cur_us = esc_ramp_step(cur_us, tgt_us, ESC_RAMP_UP_US_PER_S, ESC_RAMP_DOWN_US_PER_S, dt > 100 ? 100 : dt);
  write_us(cur_us);
}

bool EscSpindle::set_target_us(const uint16_t us_in) {
  const uint16_t us = constrain(us_in, ESC_IDLE_US, ESC_MAX_US);
  if (us > ESC_IDLE_US && !armed) {
    SERIAL_ECHO_MSG("ESC not armed yet");
    return false;
  }
  tgt_us = us;
  return true;
}

bool EscSpindle::set_percent(const uint8_t pct_in) {
  const uint8_t pct = _MIN(pct_in, 100);
  if (!set_target_us(esc_percent_to_us(pct, ESC_IDLE_US, ESC_START_US, ESC_MAX_US))) return false;
  menu_percent = pct;
  if (pct) last_run_percent = pct;
  return true;
}

void EscSpindle::wait_armed() {
  const millis_t timeout = millis() + ESC_ARM_TIME_MS + 2000UL;
  while (!armed && PENDING(millis(), timeout)) idle();
}

void EscSpindle::wait_until_settled() {
  const millis_t timeout = millis() + 20000UL;
  while (cur_us != tgt_us && armed && PENDING(millis(), timeout)) idle();
}

void EscSpindle::kill() {
  cur_us = tgt_us = ESC_IDLE_US;
  menu_percent = 0;
  write_us(ESC_IDLE_US);
}

/**
 * M3 / M4: spindle on (ramped). Waits for the ramp to finish so the next move starts at speed.
 */
void GcodeSuite::M3_M4(const bool) {
  planner.synchronize();              // Finish queued moves first so spindle changes stay in order
  esc.wait_armed();
  if (parser.seenval('U'))
    esc.set_target_us(parser.value_ushort());
  else
    esc.set_percent(parser.seenval('S') ? (uint8_t)constrain(parser.value_int(), 0, 100) : esc.last_run_percent);
  esc.wait_until_settled();
}

/**
 * M5: spindle off (ramped).
 */
void GcodeSuite::M5() {
  planner.synchronize();
  esc.set_percent(0);
  esc.wait_until_settled();
}

#endif // ESC_SPINDLE
