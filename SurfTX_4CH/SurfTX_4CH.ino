/*
  SurfTX_4CH v1.8 - Low-Latency Optimized Firmware (Hardware-Compatible)
  Based on doohans/arduino_surface_TX_4ch (GPL v3)

  v1.8 Response-Tuning Improvements over v1.7:
  - Non-blocking sliced LCD renderer (1 single 8px U8g2 tile page per loop()):
    eliminates 50~70ms full-frame LCD stalls -> readPots() runs at 300~500 Hz!
  - Fast 500kHz ADC clock (matched to 100nF pot caps) + MUX settle + 2x burst avg (<0.4ms total)
  - Timer1 CTC wrap-around safety guard + 0.0us drift
  - Snappier button debounce/repeat and 1S Li-ion default alarm (3.2V)
*/

#include <SPI.h>
#include <EEPROM.h>
#include <U8g2lib.h>
#include "Config.h"

void handleKeyInput(uint8_t pressedKey) {
  if (screen == 0) {
    if (pressedKey == 2) {
      screen = 1;
      menuActual = 0;
      menuSubActual = 1;
      menuPage = 0;
    }
    return;
  }

  if (screen == 1) {
    if (pressedKey == 2) {
      screen = 2;
      menuActual = menuSubActual;
      menuSubActual = 1;
      menuSubModel = modelActual;
      modelPage = modelActual / 10;

      if (menuActual == 4) {
        saveCurrentModelToEeprom();
        saveMsgStartMs = millis();
      }
    } else if (pressedKey == 3) {
      if (menuSubActual < MENU_COUNT) {
        menuSubActual++;
        menuPage = (menuSubActual - 1) / 5;
      }
    } else if (pressedKey == 1) {
      if (menuSubActual > 1) {
        menuSubActual--;
        menuPage = (menuSubActual - 1) / 5;
      } else {
        screen = 0;
        menuActual = 0;
        menuSubActual = 1;
        menuPage = 0;
      }
    }
    return;
  }

  if (menuActual == 4) return;

  if (pressedKey == 2) {
    switch (menuActual) {
      case 1:
        bitWrite(servoReverse, menuSubActual - 1, !bitRead(servoReverse, menuSubActual - 1));
        break;
      case 2:
        drSelection = (drSelection != 0xFF) ? 0xFF : (menuSubActual - 1);
        break;
      case 3:
        modelActual = menuSubModel;
        EEPROM.update(actualModelEepromAddr, modelActual);
        storedDataEeprom(modelActual);
        screen = 0;
        menuActual = 0;
        menuSubActual = 1;
        break;
      case 5:
        subTrimSelection = (subTrimSelection != 0xFF) ? 0xFF : (menuSubActual - 1);
        break;
      case 6:
        modelNameSelection = (modelNameSelection != 0xFF) ? 0xFF : (menuSubActual - 1);
        break;
      case 7:
        expSelection = (expSelection != 0xFF) ? 0xFF : (menuSubActual - 1);
        break;
      case 8:
        epaSelection = (epaSelection != 0xFF) ? 0xFF : (menuSubActual - 1);
        break;
    }
    return;
  }

  if (pressedKey == 3) {
    switch (menuActual) {
      case 1:
        if (menuSubActual < CHANNELS) menuSubActual++;
        break;
      case 2:
        if (drSelection == 0xFF) {
          if (menuSubActual < 6) menuSubActual++;
        } else if ((drSelection & 1) == 0) {
          if (dual_rate_low[drSelection >> 1] > 0) dual_rate_low[drSelection >> 1]--;
        } else {
          if (dual_rate_hi[drSelection >> 1] > 0) dual_rate_hi[drSelection >> 1]--;
        }
        break;
      case 3:
        if (menuSubModel < MODELS - 1) {
          menuSubModel++;
          modelPage = menuSubModel / 10;
        }
        break;
      case 5:
        if (subTrimSelection == 0xFF) {
          if (menuSubActual < 2) menuSubActual++;
        } else if (subTrim[subTrimSelection] > -potCenter) {
          subTrim[subTrimSelection]--;
        }
        break;
      case 6:
        if (modelNameSelection == 0xFF) {
          if (menuSubActual < 5) menuSubActual++;
        } else if (modelName[modelNameSelection] > 0x20) {
          modelName[modelNameSelection]--;
        }
        break;
      case 7:
        if (expSelection == 0xFF) {
          if (menuSubActual < 2) menuSubActual++;
        } else if (expo[expSelection] > 0) {
          expo[expSelection]--;
        }
        break;
      case 8:
        if (epaSelection == 0xFF) {
          if (menuSubActual < 2) menuSubActual++;
        } else if (epa[epaSelection] > 0) {
          epa[epaSelection]--;
        }
        break;
    }
    return;
  }

  if (pressedKey == 1) {
    switch (menuActual) {
      case 1:
        if (menuSubActual > 1) {
          menuSubActual--;
        } else {
          screen = 1;
          menuSubActual = 1;
          menuActual = 0;
        }
        break;
      case 2:
        if (drSelection == 0xFF) {
          if (menuSubActual < 2) { screen = 1; menuSubActual = 2; menuActual = 0; }
          else menuSubActual--;
        } else if ((drSelection & 1) == 0) {
          if (dual_rate_low[drSelection >> 1] < drMax) dual_rate_low[drSelection >> 1]++;
        } else {
          if (dual_rate_hi[drSelection >> 1] < drMax) dual_rate_hi[drSelection >> 1]++;
        }
        break;
      case 3:
        if (menuSubModel > 0) {
          menuSubModel--;
          modelPage = menuSubModel / 10;
        } else {
          screen = 1;
          menuSubActual = 3;
          menuActual = 0;
        }
        break;
      case 5:
        if (subTrimSelection == 0xFF) {
          if (menuSubActual < 2) { screen = 1; menuSubActual = 5; menuActual = 0; }
          else menuSubActual--;
        } else if (subTrim[subTrimSelection] < potCenter) {
          subTrim[subTrimSelection]++;
        }
        break;
      case 6:
        if (modelNameSelection == 0xFF) {
          if (menuSubActual < 2) { screen = 1; menuSubActual = 6; menuActual = 0; }
          else menuSubActual--;
        } else if (modelName[modelNameSelection] < 0x7E) {
          modelName[modelNameSelection]++;
        }
        break;
      case 7:
        if (expSelection == 0xFF) {
          if (menuSubActual < 2) { screen = 1; menuSubActual = 7; menuActual = 0; }
          else menuSubActual--;
        } else if (expo[expSelection] < 9) {
          expo[expSelection]++;
        }
        break;
      case 8:
        if (epaSelection == 0xFF) {
          if (menuSubActual < 2) { screen = 1; menuSubActual = 8; menuActual = 0; }
          else menuSubActual--;
        } else if (epa[epaSelection] < 100) {
          epa[epaSelection]++;
        }
        break;
    }
  }
}

void setup() {
  u8g2.begin();
  u8g2.setFlipMode(1);
  u8g2.setContrast(LCD_CONTRAST);
  u8g2.setFont(u8g2_font_6x10_tr);

  // Boot Screen
  u8g2.firstPage();
  do {
    char verBuf[8];
    printProgmemChar(0, 7, 18);
    strcpy_P(verBuf, ver_str);
    u8g2.setCursor(6, 7);
    u8g2.print(verBuf);
    u8g2.drawXBMP(0, 14, logo_width, logo_height, logo);
  } while (u8g2.nextPage());

  // ADC setup: 500 kHz (~26us/conversion, ideal for pots with 100nF bypass caps)
  ADCSRA &= ~((1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0));
#if F_CPU == 16000000L
  ADCSRA |= (1 << ADPS2) | (1 << ADPS0); // Prescaler 32 -> 500 kHz
#else
  ADCSRA |= (1 << ADPS2);                // Prescaler 16 -> 500 kHz
#endif
  ADMUX = (ADMUX & ~(1 << REFS1)) | (1 << REFS0);
  ADCSRB &= ~((1 << ADTS2) | (1 << ADTS1) | (1 << ADTS0));
  ADCSRA |= (1 << ADEN) | (1 << ADSC);
  while (ADCSRA & (1 << ADSC));
  DIDR0 = 0x3F;
  DIDR1 = 0x03;

  pinMode(buttonSelect, INPUT_PULLUP);
  pinMode(buttonUp, INPUT_PULLUP);
  pinMode(buttonDown, INPUT_PULLUP);
  pinMode(swDR, INPUT_PULLUP);
  pinMode(swB, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);

  initSwitches();

  uint16_t initBatt = read_adc(7);
  total = 0;
  for (uint8_t i = 0; i < numReadings; i++) {
    readings[i] = initBatt;
    total += initBatt;
  }

  ppm[0] = servoCenter;
  ppm[1] = servoCenter;
  ppm[2] = ppmMin;
  ppm[3] = ppmMin;

  configTimer1();
  delay(100);

  // Hold DOWN on power ON to erase/reset model memory (preserves calibration)
  if ((PIND & (1 << buttonDown)) == 0) {
    bool isWait = true;

    u8g2.firstPage();
    do {
      printProgmemStr(30, 20, messages, 5);
      printProgmemChar(92, 20, 15);
      printProgmemChar(25, 40, 2);
      printProgmemChar(32, 40, 10);
      printProgmemStr(39, 40, channel_name, 9);
      printProgmemChar(75, 40, 4);
      printProgmemChar(82, 40, 10);
      printProgmemStr(89, 40, channel_name, 4);
    } while (u8g2.nextPage());

    while (readKeysRaw() == 3) delay(10);

    while (isWait) {
      uint8_t k = readKeysRaw();
      if (k == 1) {
        isWait = false;
      } else if (k == 2) {
        isWait = false;
        resetEeprom();
        u8g2.firstPage();
        do {
          printProgmemStr(35, 20, messages, 5);
        } while (u8g2.nextPage());
        delay(500);
      }
    }
    while (readKeysRaw() != 0) delay(10);
  }

  modelActual = storedDataEeprom(255);
  delay(800);
  invalidateLcd();
}

void loop() {
  static uint32_t lastBattMs = 0;

  if (statusCalib) {
    if (readKeysRaw() == 2) {
      Calibration();
    }
    statusCalib = false;
  }

  // 1. Real-time TX control path: runs EVERY ~2-3ms (between every single LCD slice!)
  readSwitches();
  readPots();

  uint32_t now = millis();

  // 2. Non-blocking Save confirmation auto-exit (Menu 4)
  if (screen == 2 && menuActual == 4) {
    if (now - saveMsgStartMs >= SAVE_MSG_DURATION_MS) {
      screen = 1;
      menuActual = 0;
      menuSubActual = 4;
      invalidateLcd();
    }
  }

  // 3. Battery monitor (10 Hz)
  if (now - lastBattMs >= BATT_CHECK_MS) {
    lastBattMs = now;
    batteryCheck();
  }

  // 4. Non-blocking button polling
  uint8_t keyEvent = pollKeyEvent();
  if (keyEvent != 0) {
    handleKeyInput(keyEvent);
    invalidateLcd();
  }

  // 5. Incremental LCD rendering: draws ONLY 1 single 8px tile page per loop()!
  serviceLcd(now);
}
