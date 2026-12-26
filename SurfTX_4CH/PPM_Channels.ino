// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Low-latency Control Processing (< 0.4ms for all 4 channels)
// - Uses fast 500kHz ADC (2x burst avg on STR/THR)
// - Overflow-free Dual Rate & EPA math, signed pot offset, atomic ppm[] writes
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void readPots() {
  for (uint8_t i = 0; i < CHANNELS; i++) {
    int16_t tempPPM = servoCenter;

    if (i < 2) {
      raw_Pots[i] = read_adc_fast(i);

      int16_t gap = (int16_t)calibration[i][1] - (int16_t)centerPos[i];
      int16_t gapTemp = (int16_t)centerPos[i] - (int16_t)calibration[i][0];
      if (gap < gapTemp) gap = gapTemp;
      if (gap <= (int16_t)deadBand) gap = (int16_t)deadBand + 1;

      int16_t centerOffset = (int16_t)potCenter - (int16_t)centerPos[i];
      int16_t potVal = (int16_t)raw_Pots[i] + centerOffset;

      int16_t minBound = (int16_t)calibration[i][0] + centerOffset;
      int16_t maxBound = (int16_t)calibration[i][1] + centerOffset;
      if (potVal < minBound) potVal = minBound;
      if (potVal > maxBound) potVal = maxBound;
      pots[i] = potVal;

      int16_t dRateVal = 0;
      int16_t dRateVal_bwd = 0;

      if (dr_check == 1) {
        dRateVal = 500 - (5 * (int16_t)dual_rate_low[i]);
        if (i == 1) dRateVal_bwd = 500 - (5 * (int16_t)dual_rate_low[2]);
      } else if (dr_check == 2) {
        dRateVal = 500 - (5 * (int16_t)dual_rate_hi[i]);
        if (i == 1) dRateVal_bwd = 500 - (5 * (int16_t)dual_rate_hi[2]);
      }

      int16_t trimServoCenter = servoCenter + subTrim[i];
      int16_t trimPpmMin = ppmMin + dRateVal + subTrim[i];
      int16_t trimPpmMax = ppmMax - dRateVal + subTrim[i];

      if (potVal < ((int16_t)potCenter - (int16_t)deadBand)) {
        if (i == 1) trimPpmMin = ppmMin + dRateVal_bwd + subTrim[i];
        tempPPM = (int16_t)map(potVal, potCenter - gap, potCenter - deadBand, trimPpmMin, trimServoCenter);
        tempPPM = constrain(tempPPM, trimPpmMin, trimServoCenter);
        if (expo[i] > 0) {
          tempPPM = calc_expo(trimServoCenter, tempPPM, trimPpmMin, expo[i]);
        }
      } else if (potVal > ((int16_t)potCenter + (int16_t)deadBand)) {
        int16_t upperEnd = (gap > (int16_t)deadBand + 1) ? (potCenter + gap - 1) : (potCenter + gap);
        tempPPM = (int16_t)map(potVal, potCenter + deadBand, upperEnd, trimServoCenter, trimPpmMax);
        tempPPM = constrain(tempPPM, trimServoCenter, trimPpmMax);
        if (expo[i] > 0) {
          tempPPM = calc_expo(trimServoCenter, tempPPM, trimPpmMax, expo[i]);
        }
      } else {
        tempPPM = trimServoCenter;
      }

      int16_t epaAmt = 500 - (5 * (int16_t)epa[i]);
      int16_t epaMin = ppmMin + epaAmt + subTrim[i];
      int16_t epaMax = ppmMax - epaAmt + subTrim[i];
      if (epaMin > epaMax) {
        epaMin = trimServoCenter;
        epaMax = trimServoCenter;
      }
      tempPPM = constrain(tempPPM, epaMin, epaMax);

      if (bitRead(servoReverse, i)) {
        tempPPM = ppmMax - tempPPM + ppmMin;
      }
      tempPPM = constrain(tempPPM, ppmMin, ppmMax);

    } else if (i == 2) {
      if (bitRead(servoReverse, 2)) {
        tempPPM = (read_adc(6) < 500) ? ppmMax : ppmMin;
      } else {
        raw_Pots[2] = read_adc(2);
        if (calibration[2][1] > calibration[2][0]) {
          tempPPM = (int16_t)map(raw_Pots[2], calibration[2][0], calibration[2][1], ppmMin, ppmMax);
          tempPPM = constrain(tempPPM, ppmMin, ppmMax);
        } else {
          tempPPM = servoCenter;
        }
      }
    } else if (i == 3) {
      if (bitRead(servoReverse, 3)) {
        tempPPM = (digitalRead(swB) == LOW) ? ppmMax : ppmMin;
      } else {
        raw_Pots[3] = read_adc(3);
        if (calibration[3][1] > calibration[3][0]) {
          tempPPM = (int16_t)map(raw_Pots[3], calibration[3][0], calibration[3][1], ppmMin, ppmMax);
          tempPPM = constrain(tempPPM, ppmMin, ppmMax);
        } else {
          tempPPM = servoCenter;
        }
      }
    }

    uint8_t oldSREG = SREG;
    cli();
    ppm[i] = (uint16_t)tempPPM;
    SREG = oldSREG;
  }
}
