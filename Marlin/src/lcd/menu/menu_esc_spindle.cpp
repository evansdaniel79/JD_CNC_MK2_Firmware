/**
 * JD CNC MK2 - LCD Spindle menu
 *
 *  Arm ESC   Drops the spindle to idle and re-runs the arm timer. The ESC also arms
 *            itself automatically at boot, so this is only needed to recover.
 *  Speed %   0 to 100. Changes apply live and ramp smoothly. 0 = stopped.
 */

#include "../../inc/MarlinConfig.h"

#if HAS_MARLINUI_MENU && ENABLED(ESC_SPINDLE)

#include "menu_item.h"
#include "../../feature/esc_spindle.h"

void menu_esc_spindle() {
  START_MENU();
  BACK_ITEM(MSG_MAIN_MENU);

  STATIC_ITEM_F(esc.is_armed() ? F("ESC: ARMED") : F("ESC: NOT ARMED"), SS_DEFAULT|SS_INVERT);

  ACTION_ITEM_F(F("Arm ESC"), []{ esc.arm(); });

  EDIT_ITEM_FAST_F(uint8, F("Speed %"), &esc.menu_percent, 0, 100, []{
    if (!esc.set_percent(esc.menu_percent)) esc.menu_percent = 0;   // Refused (not armed): snap back to 0
  });

  END_MENU();
}

#endif // HAS_MARLINUI_MENU && ESC_SPINDLE
