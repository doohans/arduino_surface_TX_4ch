// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Hardware Timer1 CTC PPM Generator
// - Explicit HIGH/LOW polarity control
// - Exact CTC TOP = ticks - 1 (0.0us drift)
// - Wrap-around guard protects against any rare interrupt stall during EEPROM writes
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void configTimer1() {
  cli();

  DDRD |= _BV(sigPin);
#if onState == 0
  PORTD |= _BV(sigPin);
#else
  PORTD &= ~_BV(sigPin);
#endif

  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1  = 0;

  OCR1A = (uint16_t)(ppmPulse * OCR_MUL) - 1U;
  TCCR1B |= (1 << WGM12);    // CTC mode
  TCCR1B |= (1 << CS11);     // Prescaler 8 (0.5us/tick @ 16MHz)

  TIMSK1 |= (1 << OCIE1A);
  sei();
}

ISR(TIMER1_COMPA_vect) {
  static bool inPulse = true;
  static uint8_t curChan = 0;
  static uint16_t frameUsedUs = 0;
  uint16_t nextOcr;

  if (inPulse) {
#if onState == 0
    PORTD &= ~_BV(sigPin);
#else
    PORTD |= _BV(sigPin);
#endif
    nextOcr = (uint16_t)(ppmPulse * OCR_MUL) - 1U;
    inPulse = false;
  } else {
#if onState == 0
    PORTD |= _BV(sigPin);
#else
    PORTD &= ~_BV(sigPin);
#endif
    inPulse = true;

    if (curChan >= CHANNELS) {
      curChan = 0;
      frameUsedUs += ppmPulse;
      uint16_t syncUs = (ppmLong > (frameUsedUs + 4000U)) ? (ppmLong - frameUsedUs) : 4000U;
      nextOcr = (uint16_t)(syncUs * OCR_MUL) - 1U;
      frameUsedUs = 0;
    } else {
      uint16_t chVal = ppm[curChan];
      if (chVal < ppmMin) chVal = ppmMin;
      else if (chVal > ppmMax) chVal = ppmMax;

      nextOcr = (uint16_t)((chVal - ppmPulse) * OCR_MUL) - 1U;
      frameUsedUs += chVal;
      curChan++;
    }
  }

  // Guard against missed compare match if global IRQs were ever stalled > 300us
  if (TCNT1 >= nextOcr) {
    TCNT1 = 0;
  }
  OCR1A = nextOcr;
}
