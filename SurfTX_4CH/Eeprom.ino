// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// EEPROM Storage (100% compatible with original SurfTX memory map)
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void EEPROMWriteInt(int p_address, int p_value) {
  EEPROM.write(p_address, (uint8_t)(p_value & 0xFF));
  EEPROM.write(p_address + 1, (uint8_t)((p_value >> 8) & 0xFF));
}

int EEPROMReadInt(int p_address) {
  uint8_t b0 = EEPROM.read(p_address);
  uint8_t b1 = EEPROM.read(p_address + 1);
  return (int16_t)((uint16_t)b0 | ((uint16_t)b1 << 8));
}

void EEPROMUpdateInt(int p_address, int p_value) {
  EEPROM.update(p_address, (uint8_t)(p_value & 0xFF));
  EEPROM.update(p_address + 1, (uint8_t)((p_value >> 8) & 0xFF));
}

void resetEeprom() {
  EEPROM.update(dualRateSwEepromAddr, 0);
  EEPROM.update(actualModelEepromAddr, 0);

  for (uint8_t j = 0; j < MODELS; j++) {
    uint16_t eepromPos = (uint16_t)numBytesPerModel * j;

    for (uint8_t i = 0; i < 5; i++) EEPROM.update(eepromPos++, 0x5F);
    EEPROM.update(eepromPos++, 0x00);

    for (uint8_t i = 0; i < 2; i++) {
      EEPROMUpdateInt(eepromPos, 0);
      eepromPos += 2;
    }
    for (uint8_t i = 0; i < 3; i++) {
      EEPROM.update(eepromPos++, 75);
      EEPROM.update(eepromPos++, 100);
    }
    for (uint8_t i = 0; i < 2; i++) EEPROM.update(eepromPos++, 0);
    for (uint8_t i = 0; i < 2; i++) EEPROM.update(eepromPos++, 100);
  }
}

void saveCurrentModelToEeprom() {
  uint16_t eepromPos = (uint16_t)numBytesPerModel * modelActual;

  EEPROM.update(actualModelEepromAddr, modelActual);

  for (uint8_t i = 0; i < 5; i++) EEPROM.update(eepromPos++, (uint8_t)modelName[i]);
  EEPROM.update(eepromPos++, servoReverse);

  for (uint8_t i = 0; i < 2; i++) {
    EEPROMUpdateInt(eepromPos, subTrim[i]);
    eepromPos += 2;
  }
  for (uint8_t i = 0; i < 3; i++) {
    EEPROM.update(eepromPos++, dual_rate_low[i]);
    EEPROM.update(eepromPos++, dual_rate_hi[i]);
  }
  for (uint8_t i = 0; i < 2; i++) EEPROM.update(eepromPos++, expo[i]);
  for (uint8_t i = 0; i < 2; i++) EEPROM.update(eepromPos++, epa[i]);
}

uint8_t storedDataEeprom(uint8_t mod) {
  dr_check = EEPROM.read(dualRateSwEepromAddr);
  if (dr_check > 2) dr_check = 0;

  if (mod == 255) {
    mod = EEPROM.read(actualModelEepromAddr);
  }
  if (mod >= MODELS) mod = 0;

  uint16_t eepromPos = (uint16_t)numBytesPerModel * mod;

  for (uint8_t i = 0; i < 5; i++) {
    char c = (char)EEPROM.read(eepromPos++);
    if (c < 0x20 || c > 0x7E) c = '_';
    modelName[i] = c;
  }
  modelName[5] = '\0';

  servoReverse = EEPROM.read(eepromPos++) & 0x0F;

  for (uint8_t i = 0; i < 2; i++) {
    int16_t v = EEPROMReadInt(eepromPos);
    eepromPos += 2;
    subTrim[i] = constrain(v, -potCenter, potCenter);
  }

  for (uint8_t i = 0; i < 3; i++) {
    uint8_t lowV = EEPROM.read(eepromPos++);
    uint8_t hiV  = EEPROM.read(eepromPos++);
    dual_rate_low[i] = (lowV > drMax) ? 75 : lowV;
    dual_rate_hi[i]  = (hiV > drMax)  ? 100 : hiV;
  }

  for (uint8_t i = 0; i < 2; i++) {
    uint8_t e = EEPROM.read(eepromPos++);
    expo[i] = (e > 9) ? 0 : e;
  }

  for (uint8_t i = 0; i < 2; i++) {
    uint8_t ep = EEPROM.read(eepromPos++);
    epa[i] = (ep > 100) ? 100 : ep;
  }

  for (uint8_t i = 0; i < CHANNELS; i++) {
    uint16_t posEeprom = 1000 + (i * 4);
    uint16_t cMin = (uint16_t)EEPROMReadInt(posEeprom);
    uint16_t cMax = (uint16_t)EEPROMReadInt(posEeprom + 2);
    if (cMin >= cMax || cMax > potMax) {
      cMin = potMin;
      cMax = potMax;
    }
    calibration[i][0] = cMin;
    calibration[i][1] = cMax;
  }

  for (uint8_t i = 0; i < 2; i++) {
    uint16_t posEeprom = 1016 + (i * 2);
    uint16_t cPos = (uint16_t)EEPROMReadInt(posEeprom);
    if (cPos < calibration[i][0] || cPos > calibration[i][1]) {
      cPos = (calibration[i][0] + calibration[i][1]) >> 1;
    }
    centerPos[i] = cPos;
  }

  return mod;
}
