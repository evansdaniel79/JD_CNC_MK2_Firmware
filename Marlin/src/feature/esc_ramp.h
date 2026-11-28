/**
 * JD CNC MK2 - ESC spindle ramp math
 *
 * Pure integer helper with no Marlin dependencies so it can be unit tested on a PC.
 */
#pragma once

#include <stdint.h>

/**
 * Move a pulse width one step toward its target, limited by a slew rate.
 *
 * cur, tgt     - current and target pulse width (µs)
 * up_us_s      - maximum speed-up rate   (µs per second)
 * down_us_s    - maximum slow-down rate  (µs per second)
 * dt_ms        - time since the last step (ms)
 *
 * Always moves at least 1 µs per call so a very slow rate can never stall,
 * and never overshoots the target.
 */
static inline uint16_t esc_ramp_step(const uint16_t cur, const uint16_t tgt,
                                     const uint16_t up_us_s, const uint16_t down_us_s,
                                     const uint16_t dt_ms) {
  if (cur == tgt) return cur;
  const bool rising = tgt > cur;
  const uint32_t rate = rising ? up_us_s : down_us_s;
  uint32_t step = (rate * dt_ms) / 1000UL;
  if (step == 0) step = 1;
  const uint16_t diff = rising ? (tgt - cur) : (cur - tgt);
  if (step >= diff) return tgt;
  return rising ? (uint16_t)(cur + step) : (uint16_t)(cur - step);
}

/**
 * Convert a pulse width back to a speed percentage (inverse of esc_percent_to_us).
 * <= idle_us -> 0, anything above idle but below start_us -> 1.
 */
static inline uint8_t esc_us_to_percent(const uint16_t us, const uint16_t idle_us,
                                        const uint16_t start_us, const uint16_t max_us) {
  if (us <= idle_us) return 0;
  if (us <= start_us) return 1;
  if (us >= max_us) return 100;
  const uint32_t span = max_us - start_us;
  return (uint8_t)(1 + (((uint32_t)(us - start_us) * 99UL) + span / 2) / span);
}

/**
 * Convert a speed percentage to a pulse width.
 *
 * 0%        -> idle_us (stopped / armed)
 * 1%..100%  -> start_us .. max_us in a straight line
 *              (start_us is the lowest pulse that makes the motor turn)
 */
static inline uint16_t esc_percent_to_us(const uint8_t pct, const uint16_t idle_us,
                                         const uint16_t start_us, const uint16_t max_us) {
  if (pct == 0) return idle_us;
  const uint8_t p = pct > 100 ? 100 : pct;
  return (uint16_t)(start_us + ((uint32_t)(max_us - start_us) * (p - 1)) / 99UL);
}
