// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Display Driver Selection (Hardware SPI)
// Default: _1_ (128B buffer, 8 ultra-short ~2-3ms slices for non-blocking incremental rendering)
// Every single LCD slice yields immediately back to loop() so readPots() runs at 300~500 Hz!
// Optional: ALT variant if ST7565 ERC12864 looks faint / low-contrast
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// U8G2_SSD1306_128X64_NONAME_1_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ 10, /* dc=*/ 9, /* reset=*/ 8);
// U8G2_SH1106_128X64_NONAME_1_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ 10, /* dc=*/ 9, /* reset=*/ 8);
// U8G2_PCD8544_84X48_1_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ 10, /* dc=*/ 9, /* reset=*/ 8);

U8G2_ST7565_ERC12864_1_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ 10, /* dc=*/ 9, /* reset=*/ 8);
// U8G2_ST7565_ERC12864_ALT_1_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ 10, /* dc=*/ 9, /* reset=*/ 8);

#define LCD_CONTRAST 10              // Adjust (e.g., 10~45) if ST7565 contrast is faint

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// PPM Settings
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#define servoCenter 1500             // Servo center value (us)
#define ppmLong 18500U               // PPM frame length (us) -> ~54 Hz
#define ppmPulse 300U                // PPM pulse width (us)
#define onState 0                    // Polarity: 0 = negative pulse (idle HIGH), 1 = positive pulse (idle LOW)
#define sigPin PD7                   // PPM output pin (Arduino D7)
#define ppmMin 1000                  // Min PPM output (us)
#define ppmMax 2000                  // Max PPM output (us)

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Global TX Parameters
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#define CHANNELS 4                   // Number of channels
#define MODELS 30                    // Total memory models (30)
#define potMin 0                     // Pot Min reference value
#define potMax 1023                  // Pot Max reference value
#define potCenter 512                // Pot Center reference value
#define numBytesPerModel 25          // Bytes per model in EEPROM (layout preserved)
#define drMax 100                    // Maximum Dual Rate value (0~100%)

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Pin Assignment (No hardware changes)
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#define swDR 5                       // Dual Rate / Exit button (active LOW, PD5)
#define buzzer PD6                   // Buzzer pin (Arduino D6)
#define buttonSelect 4               // Button Menu/Select (PD4)
#define buttonUp 2                   // Button Up/Prev (PD2)
#define buttonDown 3                 // Button Down/Next (PD3)
#define swB 12                       // Switch B Digital pin (active LOW, D12)

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Battery & Voltage Divider Settings (1S Li-ion default; integer math)
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#define minBat 32                    // Minimum 1S battery voltage for alarm (32 = 3.2V; original was 29)
#define maxBat 42                    // Maximum 1S battery voltage (42 = 4.2V)
#define corr_volt 2                  // Correction battery voltage (0.1V unit)
#define VCC_X10 50UL                 // Arduino VCC * 10 (50 = 5.0V, 33 = 3.3V)
#define R1_KOHM 10UL                 // Voltage divider R1 in kOhm (10k; set 0UL if 1S wired directly to A7)
#define R2_KOHM 10UL                 // Voltage divider R2 in kOhm (10k)

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Boot Logo Dimensions & EEPROM Addresses
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#define logo_width 128
#define logo_height 50

#define dualRateSwEepromAddr 1022
#define actualModelEepromAddr 1023

#define MENU_COUNT 8

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Timing & Low-Latency Scheduler Constants
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#if F_CPU == 16000000L
#define OCR_MUL 2U                   // 0.5us per Timer1 tick (prescaler 8)
#else
#define OCR_MUL 1U                   // 1.0us per Timer1 tick (prescaler 8 @ 8MHz)
#endif

#define LCD_REFRESH_MS 35            // Pause between completed LCD frames (~25-28 FPS, non-blocking sliced)
#define BATT_CHECK_MS 100            // 10 Hz battery monitor
#define KEY_DEBOUNCE_MS 15           // Snappy button debounce
#define KEY_REPEAT_DELAY_MS 200      // Hold delay before auto-repeat (UP/DOWN)
#define KEY_REPEAT_RATE_MS 85        // Initial repeat rate
#define KEY_REPEAT_FAST_MS 35        // Accelerated repeat rate after sustained hold
#define SAVE_MSG_DURATION_MS 1000    // Non-blocking Save confirmation duration

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Version
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
const char ver_str[] PROGMEM = "1.8";

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Core Channel & Calibration State
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
volatile uint16_t ppm[CHANNELS];               // ISR-shared PPM output array (atomic access)
int16_t pots[CHANNELS];                        // Signed centered pot values
uint16_t calibration[CHANNELS][2];             // [ch][0]=Min, [ch][1]=Max
uint16_t raw_Pots[CHANNELS];                   // Raw ADC readings
uint16_t centerPos[2];                         // Center calibration (STR, THR)

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Menu Management State
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
uint8_t menuActual = 0;
uint8_t menuSubActual = 1;
uint8_t modelActual = 0;
uint8_t menuSubModel = 0;
uint8_t screen = 0;

uint8_t menuPage = 0;
uint8_t modelPage = 0;

uint32_t saveMsgStartMs = 0;

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Servo Management Parameters
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
uint8_t modelNameSelection = 0xFF;
uint8_t drSelection = 0xFF;
uint8_t expSelection = 0xFF;
uint8_t subTrimSelection = 0xFF;
uint8_t epaSelection = 0xFF;

uint8_t servoReverse = 0;
uint8_t dual_rate_low[3] = {75, 75, 75};
uint8_t dual_rate_hi[3]  = {100, 100, 100};
uint8_t expo[2] = {0, 0};
uint8_t epa[2]  = {100, 100};

// Deadband around stick center (30 = original; lower to 10~15 for sharper initial response if pots are clean)
uint16_t deadBand = 30;
int16_t subTrim[2] = {0, 0};

// Null-terminated 5-char model name
char modelName[6] = "_____";

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// System Flags & Buzzer State
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
bool statusCalib = true;
bool battAlarmActive = false;
bool buzzerToneOn = false;
uint8_t dr_check = 0;
uint8_t pulseBuzzer = 0;

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Battery Moving Average (Power-of-2 length)
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
const uint8_t numReadings = 8;
uint16_t readings[numReadings];
uint8_t readIndex = 0;
uint16_t total = 0;
uint16_t batt_volt = 0;
uint8_t perc_batt = 10;

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// PROGMEM String Tables
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
const char menu_0[] PROGMEM = "SERVO DIRECTION";
const char menu_1[] PROGMEM = "DUAL RATES";
const char menu_2[] PROGMEM = "MODEL SELECTION";
const char menu_3[] PROGMEM = "SAVE MODEL DATA";
const char menu_4[] PROGMEM = "SUB TRIM SETUP";
const char menu_5[] PROGMEM = "SET MODEL NAME";
const char menu_6[] PROGMEM = "EXP SETUP";
const char menu_7[] PROGMEM = "END POINT ADJ";

const char* const menu_name[] PROGMEM = {
  menu_0, menu_1, menu_2, menu_3, menu_4, menu_5, menu_6, menu_7
};

const char Message_0[] PROGMEM = "SAVE DATA";
const char Message_1[] PROGMEM = "NAME";
const char Message_2[] PROGMEM = "CALIBRATION";
const char Message_3[] PROGMEM = "Don't";
const char Message_4[] PROGMEM = "Move the Pots";
const char Message_5[] PROGMEM = "ERASE DATA";
const char Message_6[] PROGMEM = "WARNING !!!";
const char Message_7[] PROGMEM = "MIN MAX";
const char Message_8[] PROGMEM = "CENTER";

const char* const messages[] PROGMEM = {
  Message_0, Message_1, Message_2, Message_3, Message_4,
  Message_5, Message_6, Message_7, Message_8
};

const char chName_0[] PROGMEM = "STR";
const char chName_1[] PROGMEM = "THR";
const char chName_2[] PROGMEM = "CH3";
const char chName_3[] PROGMEM = "CH4";
const char chName_4[] PROGMEM = "UP";
const char chName_5[] PROGMEM = "DOWN";
const char chName_6[] PROGMEM = "SWA";
const char chName_7[] PROGMEM = "SWB";
const char chName_8[] PROGMEM = "MOD";
const char chName_9[] PROGMEM = "SEL";
const char chName_10[] PROGMEM = "DR";
const char chName_11[] PROGMEM = "VRA";
const char chName_12[] PROGMEM = "VRB";
const char chName_13[] PROGMEM = "NOR";
const char chName_14[] PROGMEM = "REV";
const char chName_15[] PROGMEM = "ON";
const char chName_16[] PROGMEM = "OFF";
const char chName_17[] PROGMEM = "PPM";
const char chName_18[] PROGMEM = "MODEL";
const char chName_19[] PROGMEM = "EXP";
const char chName_20[] PROGMEM = "FWD";
const char chName_21[] PROGMEM = "BWD";

const char* const channel_name[] PROGMEM = {
  chName_0, chName_1, chName_2, chName_3, chName_4, chName_5,
  chName_6, chName_7, chName_8, chName_9, chName_10, chName_11,
  chName_12, chName_13, chName_14, chName_15, chName_16, chName_17,
  chName_18, chName_19, chName_20, chName_21
};

// 0:S 1:T 2:Y 3:R 4:N 5:H 6:L 7:M 8:[ 9:] 10:= 11:( 12:) 13:* 14:> 15:? 16:/ 17:. 18:v 19:E 20:%
const char one_char_str[] PROGMEM = "STYRNHLM[]=()*>?/.vE%";

// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Logo XBM Bitmap for Boot Screen (128x50)
// ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
static const unsigned char logo[] U8X8_PROGMEM = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
  0x01, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x1C, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
  0x01, 0x00, 0xFF, 0x1F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0xE1, 0x31, 0x00, 0xE0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x11, 0x22,
  0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
  0x01, 0x00, 0xC9, 0x64, 0x00, 0xE0, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0xA9, 0x45, 0x00, 0x30, 0xF0, 0x03,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x69, 0x45,
  0x00, 0x30, 0xF0, 0x0F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
  0x01, 0x00, 0xC9, 0x64, 0xE0, 0x13, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x11, 0x22, 0x00, 0x90, 0x03, 0x37,
  0xE0, 0xFF, 0xFF, 0x8F, 0xFF, 0x00, 0xFC, 0x87, 0x01, 0x00, 0xE1, 0x31,
  0x00, 0xD0, 0x86, 0x2D, 0xE0, 0xFF, 0xFF, 0x8F, 0xFF, 0x01, 0xFE, 0x87,
  0x01, 0x00, 0xFF, 0x1F, 0xFE, 0x78, 0xFD, 0x7A, 0xE0, 0xFF, 0xFF, 0x0F,
  0xFF, 0x01, 0xFE, 0x83, 0x01, 0x00, 0x41, 0x01, 0x00, 0xC0, 0x86, 0x0D,
  0xE0, 0xFF, 0xFF, 0x0F, 0xFF, 0x03, 0xFF, 0x83, 0x01, 0x00, 0x41, 0x03,
  0x00, 0x80, 0x03, 0x07, 0xE0, 0xFF, 0xFF, 0x0F, 0xFE, 0x03, 0xFF, 0x81,
  0x01, 0x00, 0x79, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE0, 0xFF, 0xFF, 0x0F,
  0xFE, 0x87, 0xFF, 0x81, 0x01, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00,
  0xE0, 0xFF, 0xFF, 0x0F, 0xFC, 0x87, 0xFF, 0x80, 0x01, 0x00, 0x79, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xE0, 0xFF, 0xFF, 0x0F, 0xF8, 0xCF, 0xFF, 0x80,
  0x01, 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x1F, 0x00,
  0xF8, 0xCF, 0x7F, 0x80, 0x01, 0x00, 0x79, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xF0, 0x1F, 0x00, 0xF0, 0xFF, 0x7F, 0x80, 0x01, 0x00, 0x41, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x1F, 0x00, 0xF0, 0xFF, 0x3F, 0x80,
  0x01, 0x00, 0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x1F, 0x00,
  0xE0, 0xFF, 0x1F, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xF0, 0x1F, 0x00, 0xE0, 0xFF, 0x1F, 0x80, 0x01, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x1F, 0x00, 0xC0, 0xFF, 0x0F, 0x80,
  0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x1F, 0x00,
  0xC0, 0xFF, 0x0F, 0x80, 0x01, 0xFC, 0xC3, 0x07, 0x1F, 0xFE, 0x03, 0xFC,
  0x0F, 0xF0, 0x1F, 0x00, 0x80, 0xFF, 0x07, 0x80, 0x01, 0xFE, 0xC7, 0x07,
  0x1F, 0xFE, 0x0F, 0xFC, 0x0F, 0xF0, 0x1F, 0x00, 0x00, 0xFF, 0x07, 0x80,
  0x01, 0xFF, 0xC7, 0x07, 0x1F, 0xFE, 0x1F, 0xFC, 0x0F, 0xF0, 0x1F, 0x00,
  0x00, 0xFF, 0x03, 0x80, 0x81, 0xFF, 0xC7, 0x07, 0x1F, 0xFE, 0x3F, 0xFC,
  0x0F, 0xF0, 0x1F, 0x00, 0x80, 0xFF, 0x07, 0x80, 0x81, 0x0F, 0xC2, 0x07,
  0x1F, 0x3E, 0x3E, 0x7C, 0x00, 0xF0, 0x1F, 0x00, 0xC0, 0xFF, 0x0F, 0x80,
  0x81, 0x0F, 0xC0, 0x07, 0x1F, 0x3E, 0x3E, 0x7C, 0x00, 0xF0, 0x1F, 0x00,
  0xC0, 0xFF, 0x0F, 0x80, 0x81, 0x3F, 0xC0, 0x07, 0x1F, 0x3E, 0x3E, 0x7C,
  0x00, 0xF0, 0x1F, 0x00, 0xE0, 0xFF, 0x1F, 0x80, 0x01, 0xFF, 0xC0, 0x07,
  0x1F, 0x3E, 0x3F, 0xFC, 0x0F, 0xF0, 0x1F, 0x00, 0xE0, 0xFF, 0x1F, 0x80,
  0x01, 0xFF, 0xC3, 0x07, 0x1F, 0xFE, 0x1F, 0xFC, 0x0F, 0xF0, 0x1F, 0x00,
  0xF0, 0xFF, 0x3F, 0x80, 0x01, 0xFE, 0xC7, 0x07, 0x1F, 0xFE, 0x0F, 0xFC,
  0x0F, 0xF0, 0x1F, 0x00, 0xF0, 0xDF, 0x7F, 0x80, 0x01, 0xF8, 0xC7, 0x07,
  0x1F, 0xFE, 0x07, 0xFC, 0x0F, 0xF0, 0x1F, 0x00, 0xF8, 0xCF, 0x7F, 0x80,
  0x01, 0xE0, 0xCF, 0x07, 0x1F, 0xBE, 0x0F, 0x7C, 0x00, 0xF0, 0x1F, 0x00,
  0xFC, 0x8F, 0xFF, 0x80, 0x01, 0x80, 0xCF, 0x07, 0x1F, 0x3E, 0x1F, 0x7C,
  0x00, 0xF0, 0x1F, 0x00, 0xFC, 0x87, 0xFF, 0x80, 0x81, 0x81, 0xCF, 0x8F,
  0x1F, 0x3E, 0x1F, 0x7C, 0x00, 0xF0, 0x1F, 0x00, 0xFE, 0x07, 0xFF, 0x81,
  0x81, 0xFF, 0xC7, 0xFF, 0x0F, 0x3E, 0x3E, 0x7C, 0x00, 0xF0, 0x1F, 0x00,
  0xFE, 0x03, 0xFF, 0x83, 0x81, 0xFF, 0x87, 0xFF, 0x0F, 0x3E, 0x7E, 0x7C,
  0x00, 0xF0, 0x1F, 0x00, 0xFF, 0x03, 0xFE, 0x83, 0x81, 0xFF, 0x03, 0xFF,
  0x07, 0x3E, 0x7C, 0x7C, 0x00, 0xF0, 0x1F, 0x80, 0xFF, 0x01, 0xFE, 0x87,
  0x01, 0xFF, 0x00, 0xFE, 0x01, 0x3E, 0xFC, 0x7C, 0x00, 0xF0, 0x1F, 0x80,
  0xFF, 0x00, 0xFC, 0x87, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0xF0, 0x1F, 0xC0, 0xFF, 0x00, 0xFC, 0x8F, 0x01, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
  0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x80, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};
