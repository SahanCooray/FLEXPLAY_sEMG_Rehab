// ==================================================================
// DUAL-BAND sEMG DSP ENGINE (ESP32-S3 -> Web Serial Rehab Game)
// ==================================================================
const int emgPinFlex   = 9;   // Flexor muscle (ADC1_CH8)
const int emgPinExt    = 10;  // Extensor muscle (ADC1_CH9)
const int calButtonPin = 0;   // Onboard BOOT button for manual re-calibration

// Timing Constants (Strict 500 Hz DSP, 50 Hz Web Serial stream)
const unsigned long SAMPLE_PERIOD_US = 2000; // 1 / 500 Hz
const int SERIAL_DECIMATION          = 10;   // 500 Hz / 10 = 50 Hz output

// ------------------------------------------------------------------
// MANUAL TUNING PARAMETERS (Kept for therapist/developer control)
// ------------------------------------------------------------------
const float alpha           = 0.05f; // Envelope smoothing (lower = smoother)
const float digitalGain     = 3.0f;  // Overall signal multiplier
const float manualNoiseGate = 8.0f;  // Hard floor applied after auto-baseline subtraction
const float autoMarginMult  = 1.20f; // Headroom above measured resting noise floor

// ------------------------------------------------------------------
// OPTIMIZED BIQUAD FILTER (Direct Form II Transposed)
// ------------------------------------------------------------------
class Biquad {
  float b0, b1, b2, a1, a2;
  float z1, z2;
public:
  Biquad(float _b0, float _b1, float _b2, float _a1, float _a2)
    : b0(_b0), b1(_b1), b2(_b2), a1(_a1), a2(_a2), z1(0.0f), z2(0.0f) {}

  void reset() {
    z1 = 0.0f;
    z2 = 0.0f;
  }

  inline float process(float in) {
    float out = b0 * in + z1;
    z1 = b1 * in - a1 * out + z2;
    z2 = b2 * in - a2 * out;
    return out;
  }
};

// ------------------------------------------------------------------
// INDEPENDENT 500 Hz FILTER PIPELINES
// HPF: 20 Hz Butterworth | Notch: 50 Hz (Q=10) | LPF: 100 Hz Butterworth
// ------------------------------------------------------------------
Biquad hpf20_flex(0.8371f, -1.6742f, 0.8371f, -1.6475f, 0.7009f);
Biquad notch50_flex(0.9715f, -1.5718f, 0.9715f, -1.5718f, 0.9429f);
Biquad lpf100_flex(0.2066f, 0.4131f, 0.2066f, -0.3695f, 0.1958f);

Biquad hpf20_ext(0.8371f, -1.6742f, 0.8371f, -1.6475f, 0.7009f);
Biquad notch50_ext(0.9715f, -1.5718f, 0.9715f, -1.5718f, 0.9429f);
Biquad lpf100_ext(0.2066f, 0.4131f, 0.2066f, -0.3695f, 0.1958f);

// ------------------------------------------------------------------
// CALIBRATION & RUNTIME STATE
// ------------------------------------------------------------------
float dcOffsetFlex     = 2048.0f;
float dcOffsetExt      = 2048.0f;
float restingFloorFlex = 0.0f;
float restingFloorExt  = 0.0f;

float envFlex = 0.0f;
float envExt  = 0.0f;

unsigned long pastMicros = 0;
int decimationCounter    = 0;

// ------------------------------------------------------------------
// CROSSTALK-FREE 16x OVERSAMPLED ADC READ
// ------------------------------------------------------------------
inline float readChannel(int pin) {
  (void)analogRead(pin); // Dummy read flushes ADC multiplexer capacitance
  int sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogRead(pin);
  }
  return sum * 0.0625f; // Equivalent to sum / 16.0f
}

// ------------------------------------------------------------------
// SINGLE 500 Hz DSP STEP (Shared by Calibration & Main Loop)
// ------------------------------------------------------------------
inline void runDSPStep() {
  float avgFlex = readChannel(emgPinFlex);
  float avgExt  = readChannel(emgPinExt);

  float centerFlex = avgFlex - dcOffsetFlex;
  float centerExt  = avgExt  - dcOffsetExt;

  float filterFlex = lpf100_flex.process(notch50_flex.process(hpf20_flex.process(centerFlex)));
  float filterExt  = lpf100_ext.process(notch50_ext.process(hpf20_ext.process(centerExt)));

  float rectFlex = fabsf(filterFlex) * digitalGain;
  float rectExt  = fabsf(filterExt)  * digitalGain;

  envFlex += alpha * (rectFlex - envFlex);
  envExt  += alpha * (rectExt  - envExt);
}

// ------------------------------------------------------------------
// 3-STAGE AUTO-CALIBRATION (Keep arm relaxed for ~2.5 seconds)
// Note: Status messages contain NO commas so Web Serial ignores them
// ------------------------------------------------------------------
void calibrateSystem() {
  Serial.println("CALIBRATING_KEEP_ARM_RELAXED");

  // Reset filter histories and envelopes
  hpf20_flex.reset(); notch50_flex.reset(); lpf100_flex.reset();
  hpf20_ext.reset();  notch50_ext.reset();  lpf100_ext.reset();
  envFlex = 0.0f;
  envExt  = 0.0f;

  delay(400); // Hardware settling pause

  // STAGE 1: Measure exact DC Offset (500 samples @ 500 Hz = 1.0 sec)
  double sumFlex = 0.0;
  double sumExt  = 0.0;
  unsigned long t = micros();
  for (int i = 0; i < 500; i++) {
    while (micros() - t < SAMPLE_PERIOD_US) {}
    t += SAMPLE_PERIOD_US;
    sumFlex += readChannel(emgPinFlex);
    sumExt  += readChannel(emgPinExt);
  }
  dcOffsetFlex = (float)(sumFlex / 500.0);
  dcOffsetExt  = (float)(sumExt  / 500.0);

  // STAGE 2: Prime Biquad Filters (250 samples @ 500 Hz = 0.5 sec)
  // Flushes the initial mathematical transient spike before measuring noise
  t = micros();
  for (int i = 0; i < 250; i++) {
    while (micros() - t < SAMPLE_PERIOD_US) {}
    t += SAMPLE_PERIOD_US;
    runDSPStep();
  }

  // STAGE 3: Measure Resting Noise Floor per Channel (500 samples = 1.0 sec)
  double noiseSumFlex = 0.0;
  double noiseSumExt  = 0.0;
  t = micros();
  for (int i = 0; i < 500; i++) {
    while (micros() - t < SAMPLE_PERIOD_US) {}
    t += SAMPLE_PERIOD_US;
    runDSPStep();
    noiseSumFlex += envFlex;
    noiseSumExt  += envExt;
  }

  restingFloorFlex = (float)(noiseSumFlex / 500.0) * autoMarginMult;
  restingFloorExt  = (float)(noiseSumExt  / 500.0) * autoMarginMult;

  Serial.println("CALIBRATION_COMPLETE");
  pastMicros = micros();
  decimationCounter = 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(calButtonPin, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db); // Full 0 - 3.3V input range

  calibrateSystem();
}

void loop() {
  // Manual re-calibration trigger via Serial ('c') or onboard BOOT button
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'c' || cmd == 'C') {
      calibrateSystem();
      return;
    }
  }
  if (digitalRead(calButtonPin) == LOW) {
    delay(50); // Debounce
    if (digitalRead(calButtonPin) == LOW) {
      calibrateSystem();
      return;
    }
  }

  unsigned long present = micros();

  // Strict drift-free 500 Hz sampling loop
  if (present - pastMicros >= SAMPLE_PERIOD_US) {
    pastMicros += SAMPLE_PERIOD_US;
    // Guard against catch-up burst if a brief stall occurs
    if (present - pastMicros > 20000) {
      pastMicros = present;
    }

    runDSPStep();

    // Decimate Serial output to 50 Hz for smooth Web Serial game performance
    if (++decimationCounter >= SERIAL_DECIMATION) {
      decimationCounter = 0;

      // Subtract auto-calibrated resting noise floor
      float outFlex = envFlex - restingFloorFlex;
      float outExt  = envExt  - restingFloorExt;

      // Apply manual dead-zone gate
      if (outFlex < manualNoiseGate) outFlex = 0.0f;
      if (outExt  < manualNoiseGate) outExt  = 0.0f;

      // Strictly "flex,ext" for the HTML5 game
      Serial.printf("%.1f,%.1f\n", outFlex, outExt);
    }
  }
}