// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Non-blocking button polling with fast debounce, edge SELECT, and accelerated UP/DOWN
// Return values: 0=None, 1=UP, 2=SELECT, 3=DOWN
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
uint8_t readKeysRaw() {
  if ((PIND & (1 << buttonSelect)) == 0) return 2;
  if ((PIND & (1 << buttonUp)) == 0)     return 1;
  if ((PIND & (1 << buttonDown)) == 0)   return 3;
  return 0;
}

uint8_t pollKeyEvent() {
  static uint8_t lastRaw = 0;
  static uint8_t stableKey = 0;
  static uint32_t lastBounceMs = 0;
  static uint32_t nextRepeatMs = 0;
  static uint8_t repeatCount = 0;

  uint32_t now = millis();
  uint8_t raw = readKeysRaw();

  if (raw != lastRaw) {
    lastRaw = raw;
    lastBounceMs = now;
    return 0;
  }

  if (now - lastBounceMs < KEY_DEBOUNCE_MS) {
    return 0;
  }

  if (raw != stableKey) {
    stableKey = raw;
    repeatCount = 0;
    if (stableKey != 0) {
      nextRepeatMs = now + KEY_REPEAT_DELAY_MS;
      return stableKey;
    }
    return 0;
  }

  if (stableKey == 1 || stableKey == 3) {
    if ((int32_t)(now - nextRepeatMs) >= 0) {
      if (repeatCount < 255) repeatCount++;
      uint16_t interval = (repeatCount >= 6) ? KEY_REPEAT_FAST_MS : KEY_REPEAT_RATE_MS;
      nextRepeatMs = now + interval;
      return stableKey;
    }
  }

  return 0;
}
