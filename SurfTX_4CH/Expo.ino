// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
// Exact-symmetric 3rd-order polynomial Expo: y = (1 - k)*x + k*x^3 (pure integer math)
// +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
int16_t calc_expo(int16_t trimServoCenter, int16_t value, int16_t inEndPoint, uint8_t expoLevel) {
  if (expoLevel == 0 || value == trimServoCenter) return value;
  if (expoLevel > 9) expoLevel = 9;

  int32_t delta = (int32_t)value - trimServoCenter;
  int32_t range = (int32_t)inEndPoint - trimServoCenter;
  if (range == 0) return value;

  bool negativeDir = (range < 0);
  uint32_t absRange = negativeDir ? (uint32_t)(-range) : (uint32_t)range;
  int32_t absDeltaSigned = negativeDir ? -delta : delta;
  if (absDeltaSigned <= 0) return trimServoCenter;
  uint32_t absDelta = (uint32_t)absDeltaSigned;
  if (absDelta >= absRange) return inEndPoint;

  uint32_t x = (absDelta << 10) / absRange;
  uint32_t x2 = (x * x) >> 10;
  uint32_t x3 = (x2 * x) >> 10;

  uint32_t y = (((10UL - expoLevel) * x + (uint32_t)expoLevel * x3) + 5UL) / 10UL;
  int16_t offset = (int16_t)((y * absRange + 512UL) >> 10);

  return negativeDir ? (trimServoCenter - offset) : (trimServoCenter + offset);
}
