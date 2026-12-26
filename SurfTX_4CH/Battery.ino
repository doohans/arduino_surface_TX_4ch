// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Integer moving-average battery voltage monitor with 0.2V hysteresis
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void batteryCheck() {
  total -= readings[readIndex];
  readings[readIndex] = read_adc(7);
  total += readings[readIndex];
  readIndex = (readIndex + 1) & (numReadings - 1);

  uint16_t average = total >> 3;

  // Rounded integer voltage in 0.1V units (e.g., 42 = 4.2V)
  uint32_t num = (uint32_t)average * VCC_X10 * (R1_KOHM + R2_KOHM) + (511UL * R2_KOHM);
  uint32_t den = 1023UL * R2_KOHM;
  batt_volt = (uint16_t)(num / den) + corr_volt;

  if (maxBat > minBat) {
    int32_t mapped = ((int32_t)batt_volt - minBat) * 9L / (maxBat - minBat) + 1L;
    perc_batt = (uint8_t)constrain(mapped, 1L, 10L);
  } else {
    perc_batt = 1;
  }

  if (batt_volt <= minBat) {
    battAlarmActive = true;
  } else if (batt_volt >= (minBat + 2)) {
    battAlarmActive = false;
  }

  if (battAlarmActive) {
    perc_batt = 1;
    beep();
  } else {
    pulseBuzzer = 0;
    setBuzzerState(false);
  }
}
