// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Non-Blocking Sliced LCD Renderer (1 U8g2 tile page per loop() iteration)
// - Eliminates 50~70ms full-frame LCD blocking
// - readPots() executes between EVERY single 8px page (~2-3ms) -> 300~500 Hz TX response!
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
static bool lcdBusy = false;
static bool lcdForceRedraw = true;
static uint32_t lastLcdDoneMs = 0;
static uint8_t lcdActiveScreen = 0;
static uint8_t lcdActiveMenu = 0;

// Frame-coherent snapshots taken once at firstPage()
static uint16_t snapPPM[CHANNELS];
static bool snapSwaOn = false;
static bool snapSwbOn = false;
static char snapPageNames[10][6];
static uint8_t cachedModelPage = 0xFF;
static uint8_t cachedExpoVal = 0xFF;
static uint8_t graphY[77];

void invalidateLcd() {
  lcdBusy = false;
  lcdForceRedraw = true;
  cachedModelPage = 0xFF; // Refresh model names if edited/saved
}

void printProgmemStr(uint8_t x, uint8_t y, const char* const* table, uint8_t idx) {
  char buf[21];
  strcpy_P(buf, (char*)pgm_read_word(&(table[idx])));
  u8g2.setCursor(x, y);
  u8g2.print(buf);
}

void printProgmemChar(uint8_t x, uint8_t y, uint8_t idx) {
  char c = (char)pgm_read_byte(&(one_char_str[idx]));
  u8g2.setCursor(x, y);
  u8g2.print(c);
}

static void snapshotPPM(uint16_t dst[CHANNELS]) {
  uint8_t oldSREG = SREG;
  cli();
  for (uint8_t i = 0; i < CHANNELS; i++) {
    dst[i] = ppm[i];
  }
  SREG = oldSREG;
}

static void drawMenuHeader(uint8_t titleTable, uint8_t titleIdx, uint8_t titleX) {
  printProgmemStr(0, 7, channel_name, 18); // "MODEL"
  u8g2.setCursor(32, 7);
  u8g2.print(modelActual + 1);
  u8g2.drawHLine(0, 8, 128);
  if (titleTable == 1) {
    printProgmemStr(titleX, 7, menu_name, titleIdx);
  } else if (titleTable == 2) {
    printProgmemStr(titleX, 7, messages, titleIdx);
  }
}

// =====================================================================================
// Single-page drawing bodies (called once per slice by serviceLcd)
// =====================================================================================
static void drawScreen0Page() {
  u8g2.setFont(u8g2_font_6x10_tr);

  printProgmemStr(0, 7, channel_name, 18);
  u8g2.setCursor(32, 7);
  u8g2.print(modelActual + 1);

  if (dr_check > 0) {
    printProgmemStr(58, 7, channel_name, 10);
    printProgmemChar(72, 7, (dr_check == 1) ? 6 : 5);
  }

  u8g2.setCursor(96, 7);
  u8g2.print(batt_volt / 10);
  u8g2.drawPixel(101, 7);
  u8g2.setCursor(103, 7);
  u8g2.print(batt_volt % 10);
  printProgmemChar(109, 7, 18);

  u8g2.drawFrame(116, 0, 11, 7);
  u8g2.drawBox(116, 1, perc_batt, 5);
  u8g2.drawBox(126, 2, 2, 3);

  u8g2.setFont(u8g2_font_VCR_OSD_tr);
  printProgmemChar(0, 28, 14);
  u8g2.drawStr(15, 28, modelName);

  u8g2.setFont(u8g2_font_5x7_tr);
  u8g2.setFontMode(1);
  u8g2.setDrawColor(2);
  u8g2.drawBox(88, 11, 8, 18);
  for (uint8_t i = 0; i < 2; i++) {
    printProgmemChar(90, 19 + i * 8, (i == 0) ? 1 : 3);
    printProgmemChar(98, 19 + i * 8, i);
    u8g2.setCursor(106, 19 + i * 8);
    u8g2.print(subTrim[i]);
  }
  u8g2.setDrawColor(1);
  u8g2.drawFrame(88, 11, 40, 18);
  u8g2.setFontMode(0);

  printProgmemChar(5, 41, 0);
  printProgmemChar(5, 53, 1);
  u8g2.drawVLine(63, 32, 24);

  for (uint8_t i = 0; i < 2; i++) {
    uint8_t yBar = 34 + (i * 12);
    uint8_t valBar = (uint8_t)constrain(((int16_t)snapPPM[i] - ppmMin) / 10, 0, 100);

    u8g2.drawFrame(13, yBar, 101, 8);
    if (valBar < 50) {
      u8g2.drawBox(14 + valBar, yBar, 50 - valBar, 8);
    } else if (valBar > 50) {
      u8g2.drawBox(64, yBar, valBar - 50, 8);
    }

    int16_t subTrimVal = subTrim[i] / 10;
    if (bitRead(servoReverse, i)) subTrimVal = -subTrimVal;

    int16_t epaHalf = epa[i] >> 1;
    u8g2.drawVLine(constrain(63 - epaHalf + subTrimVal, 13, 113), yBar + 1, 2);
    u8g2.drawVLine(constrain(63 + epaHalf + subTrimVal, 13, 113), yBar + 1, 2);

    if (dr_check == 1 || dr_check == 2) {
      uint8_t* drArr = (dr_check == 1) ? dual_rate_low : dual_rate_hi;
      int16_t dr1 = drArr[i];
      int16_t dr2 = drArr[i];
      if (i == 1) {
        if (bitRead(servoReverse, i)) dr2 = drArr[2];
        else dr1 = drArr[2];
      }
      u8g2.drawVLine(constrain(63 - (dr1 >> 1) + subTrimVal, 13, 113), yBar + 5, 2);
      u8g2.drawVLine(constrain(63 + (dr2 >> 1) + subTrimVal, 13, 113), yBar + 5, 2);
    }

    printProgmemChar(117, 41 + i * 12, bitRead(servoReverse, i) ? 3 : 4);
    if (expo[i] > 0) {
      printProgmemChar(123, 41 + i * 12, 19);
    }
  }

  if (bitRead(servoReverse, 2)) {
    printProgmemStr(0, 64, channel_name, 6);
    printProgmemStr(20, 64, channel_name, snapSwaOn ? 15 : 16);
  } else {
    printProgmemStr(0, 64, channel_name, 11);
    u8g2.setCursor(20, 64);
    u8g2.print(constrain(((int16_t)snapPPM[2] - ppmMin) / 10, 0, 100));
  }

  if (bitRead(servoReverse, 3)) {
    printProgmemStr(93, 64, channel_name, 7);
    printProgmemStr(113, 64, channel_name, snapSwbOn ? 15 : 16);
  } else {
    printProgmemStr(93, 64, channel_name, 12);
    u8g2.setCursor(113, 64);
    u8g2.print(constrain(((int16_t)snapPPM[3] - ppmMin) / 10, 0, 100));
  }

  u8g2.setFont(u8g2_font_6x10_tr);
}

static void drawScreen1Page() {
  printProgmemStr(0, 7, channel_name, 18);
  u8g2.setCursor(32, 7);
  u8g2.print(modelActual + 1);
  u8g2.drawStr(48, 7, modelName);
  u8g2.drawHLine(0, 8, 128);

  u8g2.setCursor(111, 7);
  u8g2.print(menuPage + 1);
  printProgmemChar(117, 7, 16);
  u8g2.setCursor(123, 7);
  u8g2.print((MENU_COUNT - 1) / 5 + 1);

  for (uint8_t i = 1; i <= 5; i++) {
    uint8_t idx = i + (5 * menuPage);
    if (idx > MENU_COUNT) break;

    uint8_t y = 9 + (i * 10);
    if (idx == menuSubActual) {
      printProgmemChar(5, y, 13);
      printProgmemStr(14, y, menu_name, idx - 1);
    } else {
      printProgmemStr(20, y, menu_name, idx - 1);
    }
  }
}

static void drawMenu1Page() {
  drawMenuHeader(1, 0, 75);

  for (uint8_t i = 0; i < CHANNELS; i++) {
    uint8_t y = 20 + i * 13;
    if (i == menuSubActual - 1) {
      printProgmemChar(5, y, 8);
      printProgmemChar(31, y, 10);
      printProgmemChar(57, y, 9);
    }
    printProgmemStr(12, y, channel_name, i);

    uint8_t statusIdx;
    if (i < 2)       statusIdx = bitRead(servoReverse, i) ? 14 : 13;
    else if (i == 2) statusIdx = bitRead(servoReverse, 2) ? 6 : 11;
    else             statusIdx = bitRead(servoReverse, 3) ? 7 : 12;
    printProgmemStr(38, y, channel_name, statusIdx);
  }

  if (bitRead(servoReverse, 2)) {
    u8g2.drawRFrame(73, 43, 11, 20, 3);
    u8g2.drawDisc(78, 48, 3, U8G2_DRAW_ALL);
  } else {
    u8g2.drawCircle(78, 51, 9, U8G2_DRAW_ALL);
    u8g2.drawBox(66, 50, 9, 3);
    u8g2.drawDisc(78, 51, 5, U8G2_DRAW_ALL);
  }

  if (bitRead(servoReverse, 3)) {
    u8g2.drawRFrame(107, 43, 11, 20, 3);
    u8g2.drawDisc(112, 48, 3, U8G2_DRAW_ALL);
  } else {
    u8g2.drawCircle(112, 51, 9, U8G2_DRAW_ALL);
    u8g2.drawBox(100, 50, 9, 3);
    u8g2.drawDisc(112, 51, 5, U8G2_DRAW_ALL);
  }

  for (uint8_t i = 0; i < 2; i++) {
    u8g2.drawHLine(72, 20 + i * 13, 45);
    u8g2.drawVLine(94, 16 + i * 13, 4);
    int16_t px = 74 + (((int16_t)snapPPM[i] - ppmMin) / 25);
    u8g2.drawBox(constrain(px, 74, 114) - 1, 18 + (i * 13), 3, 2);
  }
}

static void drawMenu2Page() {
  uint8_t counterTemp = 0;
  for (uint8_t i = 0; i < 3; i++) {
    uint8_t y = 20 + i * 13;
    printProgmemStr(2, y, channel_name, (i > 1) ? 1 : i);
    if (i == 1 || i == 2) {
      printProgmemStr(24, y, channel_name, (i == 1) ? 20 : 21);
    }

    if (menuSubActual - 1 == counterTemp) {
      if (drSelection == counterTemp) {
        printProgmemChar(44, y, 8);
        printProgmemChar(82, y, 9);
      } else {
        printProgmemChar(44, y, 14);
      }
    }
    printProgmemChar(50, y, 6);
    printProgmemChar(58, y, 10);
    u8g2.setCursor(66, y);
    u8g2.print(dual_rate_low[i]);
    counterTemp++;

    if (menuSubActual - 1 == counterTemp) {
      if (drSelection == counterTemp) {
        printProgmemChar(83, y, 8);
        printProgmemChar(121, y, 9);
      } else {
        printProgmemChar(83, y, 14);
      }
    }
    printProgmemChar(89, y, 5);
    printProgmemChar(96, y, 10);
    u8g2.setCursor(104, y);
    u8g2.print(dual_rate_hi[i]);
    counterTemp++;
  }

  drawMenuHeader(1, 1, 68);
}

static void drawMenu3Page() {
  for (uint8_t i = 0; i < 5; i++) {
    uint8_t y = 19 + i * 10;

    uint8_t idxL = i + (10 * modelPage);
    if (idxL < MODELS) {
      u8g2.setCursor(8, y);
      u8g2.print(idxL + 1);
      u8g2.drawStr(23, y, snapPageNames[i]);
      if (idxL == menuSubModel) {
        printProgmemChar(0, y, 8);
        printProgmemChar(55, y, 9);
      }
    }

    uint8_t idxR = (i + 5) + (10 * modelPage);
    if (idxR < MODELS) {
      u8g2.setCursor(75, y);
      u8g2.print(idxR + 1);
      u8g2.drawStr(90, y, snapPageNames[i + 5]);
      if (idxR == menuSubModel) {
        printProgmemChar(67, y, 8);
        printProgmemChar(122, y, 9);
      }
    }
  }

  printProgmemStr(0, 7, channel_name, 18);
  u8g2.setCursor(32, 7);
  u8g2.print(modelActual + 1);
  u8g2.drawHLine(0, 8, 128);

  u8g2.setCursor(111, 7);
  u8g2.print(modelPage + 1);
  printProgmemChar(117, 7, 16);
  u8g2.setCursor(123, 7);
  u8g2.print((MODELS - 1) / 10 + 1);
}

static void drawMenu4Page() {
  printProgmemStr(40, 12, messages, 0);
  printProgmemStr(43, 35, channel_name, 18);
  u8g2.setCursor(78, 35);
  u8g2.print(modelActual + 1);
  for (uint8_t i = 0; i < 5; i++) {
    u8g2.setCursor(47 + i * 7, 55);
    u8g2.print(modelName[i]);
  }
}

static void drawMenu5Page() {
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t y = 20 + i * 13;
    printProgmemStr(22, y, channel_name, i);

    if (menuSubActual - 1 == i) {
      printProgmemChar(10, y, 14);
      if (subTrimSelection == i) {
        printProgmemChar(50, y, 8);
        printProgmemChar(85, y, 9);
      }
    }
    u8g2.setCursor(58, y);
    u8g2.print(subTrim[i]);
    printProgmemStr(98, y, channel_name, 17);
  }

  drawMenuHeader(1, 4, 81);
}

static void drawMenu6Page() {
  drawMenuHeader(2, 1, 100);

  u8g2.setFont(u8g2_font_VCR_OSD_tr);
  for (uint8_t i = 0; i < 5; i++) {
    u8g2.setCursor(13 + (i * 23), 45);
    u8g2.print(modelName[i]);

    if (menuSubActual - 1 == i) {
      if (modelNameSelection == i) {
        printProgmemChar(1 + (i * 23), 45, 8);
        printProgmemChar(25 + (i * 23), 45, 9);
      } else {
        printProgmemChar(1 + (i * 23), 45, 14);
      }
    }
  }
  u8g2.setFont(u8g2_font_6x10_tr);
}

static void drawMenu7Page() {
  uint8_t selCh = (menuSubActual >= 1 && menuSubActual <= 2) ? (menuSubActual - 1) : 0;
  uint8_t curExp = expo[selCh];

  for (uint8_t i = 0; i < 2; i++) {
    uint8_t y = 20 + i * 13;
    printProgmemStr(7, y, channel_name, i);
    u8g2.setCursor(34, y);
    u8g2.print(expo[i]);

    if (selCh == i) {
      if (expSelection == i) {
        printProgmemChar(28, y, 8);
        printProgmemChar(40, y, 9);
      } else {
        printProgmemChar(0, y, 14);
      }

      u8g2.drawHLine(53, 36, 75);
      u8g2.drawVLine(92, 10, 54);
      u8g2.drawFrame(53, 10, 75, 54);
      u8g2.drawLine(52, 64, 128, 10);

      if (curExp > 0) {
        for (uint8_t k = 0; k < 77; k++) {
          u8g2.drawPixel(52 + k, graphY[k]);
        }
      }
    }
  }

  drawMenuHeader(1, 6, 75);
}

static void drawMenu8Page() {
  for (uint8_t i = 0; i < 2; i++) {
    uint8_t y = 20 + i * 13;
    printProgmemStr(22, y, channel_name, i);

    if (menuSubActual - 1 == i) {
      printProgmemChar(10, y, 14);
      if (epaSelection == i) {
        printProgmemChar(50, y, 8);
        printProgmemChar(78, y, 9);
      }
    }
    u8g2.setCursor(58, y);
    u8g2.print(epa[i]);
    printProgmemChar(98, y, 20);
  }

  drawMenuHeader(1, 7, 51);
}

// =====================================================================================
// Frame Setup & Incremental Page Pump (called once per loop())
// =====================================================================================
static void prepareFrameSnapshot() {
  lcdActiveScreen = screen;
  lcdActiveMenu = menuActual;

  if (lcdActiveScreen == 0) {
    snapshotPPM(snapPPM);
    snapSwaOn = bitRead(servoReverse, 2) ? (read_adc(6) < 500) : false;
    snapSwbOn = bitRead(servoReverse, 3) ? (digitalRead(swB) == LOW) : false;
  } else if (lcdActiveScreen == 2 && lcdActiveMenu == 1) {
    snapshotPPM(snapPPM);
  } else if (lcdActiveScreen == 2 && lcdActiveMenu == 3) {
    if (cachedModelPage != modelPage) {
      cachedModelPage = modelPage;
      for (uint8_t k = 0; k < 10; k++) {
        uint8_t idx = k + (10 * modelPage);
        if (idx < MODELS) {
          uint16_t pos = (uint16_t)numBytesPerModel * idx;
          for (uint8_t j = 0; j < 5; j++) {
            char c = (char)EEPROM.read(pos++);
            snapPageNames[k][j] = (c < 0x20 || c > 0x7E) ? '_' : c;
          }
          snapPageNames[k][5] = '\0';
        }
      }
    }
  } else if (lcdActiveScreen == 2 && lcdActiveMenu == 7) {
    uint8_t selCh = (menuSubActual >= 1 && menuSubActual <= 2) ? (menuSubActual - 1) : 0;
    uint8_t curExp = expo[selCh];
    if (curExp > 0 && curExp != cachedExpoVal) {
      cachedExpoVal = curExp;
      for (int16_t j = 52; j <= 91; j++) {
        int16_t inPpm = (int16_t)map(j, 52, 91, ppmMin, servoCenter);
        int16_t outPpm = calc_expo(servoCenter, inPpm, ppmMin, curExp);
        graphY[j - 52] = (uint8_t)map(outPpm, ppmMin, servoCenter, 64, 36);
      }
      for (int16_t j = 92; j <= 128; j++) {
        int16_t inPpm = (int16_t)map(j, 91, 128, servoCenter, ppmMax);
        int16_t outPpm = calc_expo(servoCenter, inPpm, ppmMax, curExp);
        graphY[j - 52] = (uint8_t)map(outPpm, servoCenter, ppmMax, 35, 9);
      }
    }
  }
}

void serviceLcd(uint32_t now) {
  if (!lcdBusy) {
    if (!lcdForceRedraw && (now - lastLcdDoneMs < LCD_REFRESH_MS)) {
      return;
    }
    lcdForceRedraw = false;
    prepareFrameSnapshot();
    u8g2.firstPage();
    lcdBusy = true;
  }

  // Draw exactly ONE 8px tile page, then return immediately to loop()!
  if (lcdActiveScreen == 0) {
    drawScreen0Page();
  } else if (lcdActiveScreen == 1) {
    drawScreen1Page();
  } else if (lcdActiveScreen == 2) {
    switch (lcdActiveMenu) {
      case 1: drawMenu1Page(); break;
      case 2: drawMenu2Page(); break;
      case 3: drawMenu3Page(); break;
      case 4: drawMenu4Page(); break;
      case 5: drawMenu5Page(); break;
      case 6: drawMenu6Page(); break;
      case 7: drawMenu7Page(); break;
      case 8: drawMenu8Page(); break;
      default: screen = 0; menuActual = 0; lcdBusy = false; return;
    }
  }

  if (!u8g2.nextPage()) {
    lcdBusy = false;
    lastLcdDoneMs = now;
  }
}
