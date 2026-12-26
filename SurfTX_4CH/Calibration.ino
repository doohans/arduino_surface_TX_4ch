// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// 2-Step Stick Calibration (Range -> Center)
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void Calibration() {
  uint16_t curAdc[CHANNELS];

  while (readKeysRaw() != 0) delay(10);

  for (uint8_t i = 0; i < CHANNELS; i++) {
    calibration[i][0] = potCenter;
    calibration[i][1] = potCenter;
  }

  // Step 1: Min / Max Range Calibration
  statusCalib = true;
  while (statusCalib) {
    for (uint8_t i = 0; i < CHANNELS; i++) {
      curAdc[i] = read_adc_fast(i);
      if (curAdc[i] < calibration[i][0]) calibration[i][0] = curAdc[i];
      if (curAdc[i] > calibration[i][1]) calibration[i][1] = curAdc[i];
    }

    u8g2.firstPage();
    do {
      printProgmemStr(7, 7, messages, 7);
      printProgmemStr(55, 7, messages, 2);
      u8g2.drawHLine(0, 8, 128);
      u8g2.drawVLine(64, 10, 30);

      for (uint8_t i = 0; i < CHANNELS; i++) {
        uint8_t xBase = (i % 2 == 0) ? 5 : 70;
        uint8_t yBase = (i < 2) ? 20 : 35;
        printProgmemStr(xBase, yBase, channel_name, i);
        u8g2.setCursor(xBase + 25, yBase);
        u8g2.print(curAdc[i]);
      }

      printProgmemStr(2, 54, messages, 4);
      printProgmemStr(2, 64, messages, 0);
      printProgmemChar(60, 64, 10);
      printProgmemStr(70, 64, channel_name, 4);
    } while (u8g2.nextPage());

    if (readKeysRaw() == 1) {
      delay(KEY_DEBOUNCE_MS);
      if (readKeysRaw() == 1) statusCalib = false;
    }
  }

  while (readKeysRaw() != 0) delay(10);

  // Step 2: Center Position Calibration (STR & THR)
  statusCalib = true;
  while (statusCalib) {
    for (uint8_t i = 0; i < 2; i++) {
      centerPos[i] = read_adc_fast(i);
    }

    u8g2.firstPage();
    do {
      printProgmemStr(10, 7, messages, 8);
      printProgmemStr(55, 7, messages, 2);
      u8g2.drawHLine(0, 8, 128);
      u8g2.drawVLine(64, 10, 30);

      for (uint8_t i = 0; i < 2; i++) {
        uint8_t xBase = (i == 0) ? 5 : 70;
        printProgmemStr(xBase, 20, channel_name, i);
        u8g2.setCursor(xBase + 25, 20);
        u8g2.print(centerPos[i]);
      }

      printProgmemStr(2, 54, messages, 3);
      printProgmemStr(37, 54, messages, 4);
      printProgmemStr(2, 64, messages, 0);
      printProgmemChar(60, 64, 10);
      printProgmemStr(70, 64, channel_name, 4);
    } while (u8g2.nextPage());

    if (readKeysRaw() == 1) {
      delay(KEY_DEBOUNCE_MS);
      if (readKeysRaw() == 1) statusCalib = false;
    }
  }

  for (uint8_t i = 0; i < CHANNELS; i++) {
    if (calibration[i][0] >= calibration[i][1]) {
      calibration[i][0] = potMin;
      calibration[i][1] = potMax;
    }
  }
  for (uint8_t i = 0; i < 2; i++) {
    centerPos[i] = constrain(centerPos[i], calibration[i][0], calibration[i][1]);
  }

  u8g2.firstPage();
  do {
    printProgmemStr(30, 15, messages, 0);
    printProgmemStr(27, 30, messages, 2);
  } while (u8g2.nextPage());

  for (uint8_t i = 0; i < CHANNELS; i++) {
    uint16_t posEeprom = 1000 + (i * 4);
    EEPROMUpdateInt(posEeprom, calibration[i][0]);
    EEPROMUpdateInt(posEeprom + 2, calibration[i][1]);
  }
  for (uint8_t i = 0; i < 2; i++) {
    uint16_t posEeprom = 1016 + (i * 2);
    EEPROMUpdateInt(posEeprom, centerPos[i]);
  }

  delay(2000);
  while (readKeysRaw() != 0) delay(10);
  invalidateLcd();
}
