// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Low-voltage buzzer pattern with state tracking (no redundant Timer2 resets)
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
void setBuzzerState(bool enable) {
  if (enable && !buzzerToneOn) {
    tone(buzzer, 900);
    buzzerToneOn = true;
  } else if (!enable && buzzerToneOn) {
    noTone(buzzer);
    buzzerToneOn = false;
  }
}

void beep() {
  bool shouldBeep = (pulseBuzzer < 2) || (pulseBuzzer >= 4 && pulseBuzzer < 6);
  setBuzzerState(shouldBeep);

  pulseBuzzer++;
  if (pulseBuzzer >= 40) {
    pulseBuzzer = 0;
  }
}
