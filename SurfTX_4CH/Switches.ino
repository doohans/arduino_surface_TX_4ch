// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Debounced D/R (EXIT) button handler (active LOW, press-edge triggered)
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
static bool drPrevStablePressed = false;

void initSwitches() {
  drPrevStablePressed = bit_is_clear(PIND, swDR);
}

void readSwitches() {
  static bool drLastRaw = false;
  static uint32_t drLastBounceMs = 0;

  uint32_t now = millis();
  bool rawPressed = bit_is_clear(PIND, swDR);

  if (rawPressed != drLastRaw) {
    drLastRaw = rawPressed;
    drLastBounceMs = now;
    return;
  }

  if (now - drLastBounceMs < KEY_DEBOUNCE_MS) {
    return;
  }

  if (rawPressed && !drPrevStablePressed) {
    if (screen != 0) {
      screen = 0;
      menuSubActual = 1;
      menuActual = 0;
      menuPage = 0;

      drSelection = 0xFF;
      subTrimSelection = 0xFF;
      modelNameSelection = 0xFF;
      expSelection = 0xFF;
      epaSelection = 0xFF;
    } else {
      dr_check = (dr_check < 2) ? (dr_check + 1) : 0;
      EEPROM.update(dualRateSwEepromAddr, dr_check);
    }
    invalidateLcd();
  }

  drPrevStablePressed = rawPressed;
}
