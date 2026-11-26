
/*
========================================================
                  ACOUSTICGUARD
             60Hz SQUARE-WAVE VERSION
========================================================

VORTEX:
  60Hz square-wave bursts
  100ms ON / 150ms OFF
  4 bursts per second

BASS:
  Continuous 60Hz square wave

DUAL:
  Continuous 60Hz bass
  Increased amplitude during vortex bursts

AUTOMATIC:
  Same as DUAL when flame is detected

STANDBY:
  Audio OFF

PINS:
  D2  - Flame sensor (active LOW)
  D3  - Vortex button
  D4  - Bass button
  D5  - Dual button
  D11 - PWM audio output

TARGET:
  Arduino Nano ATmega328P, 16MHz

========================================================
*/

#include <avr/interrupt.h>

// ======================================================
// 1. PIN CONFIGURATION
// ======================================================

const byte FLAME_PIN = 2;

const byte VORTEX_BUTTON = 3;
const byte BASS_BUTTON   = 4;
const byte DUAL_BUTTON   = 5;

const byte AUDIO_PIN = 11;


// ======================================================
// 2. AUDIO CONFIGURATION
// ======================================================

// 60Hz at 8kHz sample rate
const uint32_t FREQUENCY_INCREMENT = 32212255UL;

// Normal bass amplitude
const uint8_t BASS_AMPLITUDE = 45;

// Increased amplitude during bursts
const uint8_t BURST_AMPLITUDE = 90;


// ======================================================
// 3. VORTEX BURST TIMING
// ======================================================

// Four bursts per second
const unsigned long BURST_ON_TIME  = 100;
const unsigned long BURST_OFF_TIME = 150;


// ======================================================
// 4. INPUT FILTERING
// ======================================================

const unsigned long BUTTON_DEBOUNCE = 35;
const unsigned long SENSOR_DEBOUNCE = 40;


// ======================================================
// 5. MODE DEFINITIONS
// ======================================================

enum Mode {
  STANDBY,
  VORTEX,
  BASS,
  DUAL,
  AUTOMATIC
};

Mode currentMode = STANDBY;


// ======================================================
// 6. BUTTON STRUCTURE
// ======================================================

struct Button {

  byte pin;
  bool lastReading;
  bool stableState;
  unsigned long lastChange;
};

Button vortexButton = {VORTEX_BUTTON, HIGH, HIGH, 0};
Button bassButton   = {BASS_BUTTON, HIGH, HIGH, 0};
Button dualButton   = {DUAL_BUTTON, HIGH, HIGH, 0};


// ======================================================
// 7. AUDIO ENGINE VARIABLES
// ======================================================

volatile uint32_t phaseAccumulator = 0;

volatile uint8_t outputAmplitude = 0;

volatile bool audioEnabled = false;


// ======================================================
// 8. TIMER1 AUDIO GENERATOR
// ======================================================

ISR(TIMER1_COMPA_vect) {

  if (!audioEnabled) {

    OCR2A = 128;

    return;
  }

  // Direct Digital Synthesis
  phaseAccumulator += FREQUENCY_INCREMENT;

  // Generate square wave
  int16_t sample;

  if (phaseAccumulator & 0x80000000UL) {

    sample = outputAmplitude;

  } else {

    sample = -((int16_t)outputAmplitude);
  }

  // Centre waveform around PWM midpoint
  int16_t pwmValue = 128 + sample;

  // Limit output
  if (pwmValue > 255) pwmValue = 255;
  if (pwmValue < 0) pwmValue = 0;

  OCR2A = (uint8_t)pwmValue;
}


// ======================================================
// 9. AUDIO CONTROL
// ======================================================

void setAudio(uint8_t amplitude) {

  noInterrupts();

  if (!audioEnabled && amplitude > 0) {

    phaseAccumulator = 0;
  }

  outputAmplitude = amplitude;

  audioEnabled = (amplitude > 0);

  interrupts();
}


void stopAudio() {

  noInterrupts();

  audioEnabled = false;

  outputAmplitude = 0;

  phaseAccumulator = 0;

  interrupts();

  OCR2A = 128;
}


// ======================================================
// 10. BUTTON READING
// ======================================================

bool buttonPressed(Button &button) {

  bool reading = digitalRead(button.pin);

  if (reading != button.lastReading) {

    button.lastReading = reading;

    button.lastChange = millis();
  }

  if (millis() - button.lastChange >= BUTTON_DEBOUNCE) {

    if (reading != button.stableState) {

      button.stableState = reading;

      if (reading == LOW) {

        return true;
      }
    }
  }

  return false;
}


// ======================================================
// 11. FLAME SENSOR
// ======================================================

bool flameDetected = false;

bool previousRawFlame = false;

unsigned long flameChangeTime = 0;


void updateFlameSensor() {

  // Active LOW flame sensor
  bool rawFlame = (digitalRead(FLAME_PIN) == LOW);

  if (rawFlame != previousRawFlame) {

    previousRawFlame = rawFlame;

    flameChangeTime = millis();
  }

  if (millis() - flameChangeTime >= SENSOR_DEBOUNCE) {

    flameDetected = rawFlame;
  }
}


// ======================================================
// 12. BURST TIMING
// ======================================================

unsigned long burstStart = 0;


void resetPattern() {

  stopAudio();

  burstStart = millis();
}


bool isBurstActive(unsigned long now) {

  unsigned long elapsed = now - burstStart;

  const unsigned long cycleTime =
    BURST_ON_TIME + BURST_OFF_TIME;

  return (elapsed % cycleTime) < BURST_ON_TIME;
}


// ======================================================
// 13. MODE SELECTION
// ======================================================

void selectMode(Mode newMode) {

  if (currentMode != newMode) {

    currentMode = newMode;

    resetPattern();

    Serial.print("MODE: ");

    switch (currentMode) {

      case STANDBY:
        Serial.println("STANDBY");
        break;

      case VORTEX:
        Serial.println("VORTEX - 60Hz BURSTS");
        break;

      case BASS:
        Serial.println("BASS - CONTINUOUS 60Hz");
        break;

      case DUAL:
        Serial.println("DUAL - 60Hz BASS + BOOSTED BURSTS");
        break;

      case AUTOMATIC:
        Serial.println("AUTOMATIC - DUAL MODE");
        break;
    }
  }
}


// ======================================================
// 14. VORTEX MODE
// ======================================================

void runVortex(unsigned long now) {

  if (isBurstActive(now)) {

    setAudio(BURST_AMPLITUDE);

  } else {

    stopAudio();
  }
}


// ======================================================
// 15. BASS MODE
// ======================================================

void runBass() {

  setAudio(BASS_AMPLITUDE);
}


// ======================================================
// 16. DUAL MODE
// ======================================================

void runDual(unsigned long now) {

  if (isBurstActive(now)) {

    // Increased amplitude during each burst
    setAudio(BURST_AMPLITUDE);

  } else {

    // Continuous bass between bursts
    setAudio(BASS_AMPLITUDE);
  }
}


// ======================================================
// 17. TIMER INITIALIZATION
// ======================================================

void initializeAudioTimers() {

  // TIMER2: FAST PWM ON D11
  TCCR2A = 0;
  TCCR2B = 0;

  DDRB |= (1 << DDB3);

  TCCR2A =
    (1 << COM2A1) |
    (1 << WGM21) |
    (1 << WGM20);

  // Approximately 62.5kHz PWM
  TCCR2B = (1 << CS20);

  OCR2A = 128;


  // TIMER1: 8kHz AUDIO INTERRUPT
  TCCR1A = 0;
  TCCR1B = 0;

  TCNT1 = 0;

  OCR1A = 249;

  TCCR1B =
    (1 << WGM12) |
    (1 << CS11);

  TIMSK1 = (1 << OCIE1A);
}


// ======================================================
// 18. SETUP
// ======================================================

void setup() {

  pinMode(FLAME_PIN, INPUT);

  pinMode(VORTEX_BUTTON, INPUT_PULLUP);
  pinMode(BASS_BUTTON, INPUT_PULLUP);
  pinMode(DUAL_BUTTON, INPUT_PULLUP);

  pinMode(AUDIO_PIN, OUTPUT);

  digitalWrite(AUDIO_PIN, LOW);

  Serial.begin(9600);

  initializeAudioTimers();

  flameChangeTime = millis();

  selectMode(STANDBY);

  Serial.println("================================");
  Serial.println("          ACOUSTICGUARD");
  Serial.println("       60Hz SQUARE SYSTEM");
  Serial.println("================================");
}


// ======================================================
// 19. MAIN LOOP
// ======================================================

void loop() {

  unsigned long now = millis();

  updateFlameSensor();


  // AUTOMATIC FLAME DETECTION
  if (flameDetected) {

    selectMode(AUTOMATIC);
  }

  else {

    if (currentMode == AUTOMATIC) {

      selectMode(STANDBY);
    }

    if (buttonPressed(vortexButton)) {

      selectMode(
        currentMode == VORTEX ? STANDBY : VORTEX
      );
    }

    else if (buttonPressed(bassButton)) {

      selectMode(
        currentMode == BASS ? STANDBY : BASS
      );
    }

    else if (buttonPressed(dualButton)) {

      selectMode(
        currentMode == DUAL ? STANDBY : DUAL
      );
    }
  }


  // MODE EXECUTION
  switch (currentMode) {

    case STANDBY:
      stopAudio();
      break;

    case VORTEX:
      runVortex(now);
      break;

    case BASS:
      runBass();
      break;

    case DUAL:
    case AUTOMATIC:
      runDual(now);
      break;
  }
}
