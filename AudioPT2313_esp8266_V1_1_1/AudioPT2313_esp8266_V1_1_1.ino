#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <PT2313.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
PT2313 audioChip;

#define CLK D5
#define DT  D6
#define SW  D7

int lastStateCLK;
int volumeVal = 20;
int bassVal   = 0;
int trebleVal = 0;
int balanceVal = 0;

int mode = 0;   
int inputSel = 0; 
bool loudnessState = false;   // untuk LOUDNESS

unsigned long buttonPressTime = 0;
bool buttonHeld = false;
unsigned long lastButtonTime = 0; // debounce timer
const unsigned long debounceDelay = 200; // ms

void setup() {
  Serial.begin(9600);

  lcd.begin();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("PT2313 Control");

  pinMode(CLK, INPUT);
  pinMode(DT, INPUT);
  pinMode(SW, INPUT_PULLUP);
  lastStateCLK = digitalRead(CLK);

  // nilai default
  audioChip.volume(volumeVal);
  audioChip.bass(bassVal);
  audioChip.treble(trebleVal);
  audioChip.balance(balanceVal);
  audioChip.loudness(loudnessState);

  delay(1000);
  lcd.clear();
  showMenu();
}

void loop() {
  rotary();
  checkButton();
}

void rotary() {
  int currentStateCLK = digitalRead(CLK);

  if (currentStateCLK != lastStateCLK && currentStateCLK == 1) {
    if (digitalRead(DT) != currentStateCLK) {
      adjustValue(1);
    } else {
      adjustValue(-1);
    }
    showMenu();
  }
  lastStateCLK = currentStateCLK;
}

void checkButton() {
  if (digitalRead(SW) == LOW) {
    if (!buttonHeld && millis() - lastButtonTime > debounceDelay) {
      buttonPressTime = millis();
      buttonHeld = true;
      lastButtonTime = millis();
    } else {
      if (buttonHeld && millis() - buttonPressTime > 1000) {
        switchInput();   // tekan lama → ganti input
        buttonHeld = false;
        lastButtonTime = millis();
      }
    }
  } else {
    if (buttonHeld) {
      if (millis() - buttonPressTime < 1000) {
        mode++;
        if (mode > 4) mode = 0;   // sekarang ada 5 mode
        showMenu();
      }
      buttonHeld = false;
      lastButtonTime = millis();
    }
  }
}

void adjustValue(int step) {
  switch (mode) {
    case 0: // Volume
      volumeVal += step;
      if (volumeVal > 30) volumeVal = 30;
      if (volumeVal < 0)  volumeVal = 0;
      audioChip.volume(volumeVal);
      break;

    case 1: // Bass
      bassVal += step;
      if (bassVal > 5) bassVal = 5;
      if (bassVal < -5) bassVal = -5;
      audioChip.bass(bassVal);
      break;

    case 2: // Treble
      trebleVal += step;
      if (trebleVal > 5) trebleVal = 5;
      if (trebleVal < -5) trebleVal = -5;
      audioChip.treble(trebleVal);
      break;

    case 3: // Balance
      balanceVal += step;
      if (balanceVal > 5) balanceVal = 5;
      if (balanceVal < -5) balanceVal = -5;
      audioChip.balance(balanceVal);
      break;

    case 4: // Loudness
      if (step != 0) {   // toggle setiap diputar
        loudnessState = !loudnessState;
        audioChip.loudness(loudnessState);
      }
      break;
  }
}

void switchInput() {
  inputSel++;
  if (inputSel > 2) inputSel = 0; 

  Wire.beginTransmission(0x44); 
  Wire.write(0x04);             
  Wire.write(inputSel);         
  Wire.endTransmission();

  // tampilkan info ganti input sebentar
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Input Changed!");
  lcd.setCursor(0, 1);
  lcd.print("Now: "); lcd.print(inputSel + 1);
  delay(700);

  // balik ke menu utama
  showMenu();
}

void showMenu() {
  lcd.clear();
  lcd.setCursor(0, 0);
  switch (mode) {
    case 0: lcd.print("Volume: "); lcd.print(volumeVal); break;
    case 1: lcd.print("Bass: "); lcd.print(bassVal); break;
    case 2: lcd.print("Treble: "); lcd.print(trebleVal); break;
    case 3: lcd.print("Balance: "); lcd.print(balanceVal); break;
    case 4: lcd.print("Loud: "); lcd.print(loudnessState ? "ON " : "OFF"); break;
  }
  lcd.setCursor(0, 1);
  lcd.print("Mode: ");
  switch (mode) {
    case 0: lcd.print("VOL"); break;
    case 1: lcd.print("BASS"); break;
    case 2: lcd.print("TREBLE"); break;
    case 3: lcd.print("BAL"); break;
    case 4: lcd.print("LOUD"); break;
  }
  lcd.print(" In:"); lcd.print(inputSel + 1);
}
