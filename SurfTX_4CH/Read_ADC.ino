// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Fast AVR ADC reading (500 kHz clock -> ~26us/conversion, matched to 100nF hardware caps)
// Includes MUX-switch settle dummy read to eliminate crosstalk from A6/A7
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
static uint8_t lastAdcChannel = 0xFF;

static inline uint16_t read_adc_once() {
  ADCSRA |= (1 << ADSC);
  while (ADCSRA & (1 << ADSC));
  return ADCW;
}

uint16_t read_adc(uint8_t channel) {
  channel &= 0x0F;
  if (channel != lastAdcChannel) {
    ADMUX = (ADMUX & 0xF0) | channel;
    lastAdcChannel = channel;
    // Discard first conversion after MUX switch (~26us) to clear S&H crosstalk
    (void)read_adc_once();
  }
  return read_adc_once();
}

// Fast 2-sample burst average (~78us total incl. MUX settle) for crisp, low-jitter STR/THR
uint16_t read_adc_fast(uint8_t channel) {
  uint16_t sum = read_adc(channel);
  sum += read_adc_once();
  return (sum + 1U) >> 1;
}
