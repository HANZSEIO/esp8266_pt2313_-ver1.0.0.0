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

unsigned long buttonPressTime = 0;
bool buttonHeld = false;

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

  audioChip.volume(volumeVal);
  audioChip.bass(bassVal);
  audioChip.treble(trebleVal);
  audioChip.balance(balanceVal);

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
    if (!buttonHeld) {
      buttonPressTime = millis();
      buttonHeld = true;
    } else {
      if (millis() - buttonPressTime > 1000) {
        switchInput();
        buttonHeld = false;
        delay(300);
      }
    }
  } else {
    if (buttonHeld) {
      if (millis() - buttonPressTime < 1000) {
        mode++;
        if (mode > 3) mode = 0;
        showMenu();
      }
      buttonHeld = false;
    }
  }
}


void adjustValue(int step) {
  switch (mode) {
    case 0:
      volumeVal += step;
      if (volumeVal > 63) volumeVal = 63;
      if (volumeVal < 0)  volumeVal = 0;
      audioChip.volume(volumeVal);
      break;

    case 1:
      bassVal += step;
      if (bassVal > 7) bassVal = 7;
      if (bassVal < -7) bassVal = -7;
      audioChip.bass(bassVal);
      break;

    case 2: 
      trebleVal += step;
      if (trebleVal > 7) trebleVal = 7;
      if (trebleVal < -7) trebleVal = -7;
      audioChip.treble(trebleVal);
      break;

    case 3:
      balanceVal += step;
      if (balanceVal > 7) balanceVal = 7;
      if (balanceVal < -7) balanceVal = -7;
      audioChip.balance(balanceVal);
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

  lcd.setCursor(0, 1);
  lcd.print("Input: "); lcd.print(inputSel + 1);
}

void showMenu() {
  lcd.clear();
  lcd.setCursor(0, 0);
  switch (mode) {
    case 0: lcd.print("Volume: "); lcd.print(volumeVal); break;
    case 1: lcd.print("Bass: "); lcd.print(bassVal); break;
    case 2: lcd.print("Treble: "); lcd.print(trebleVal); break;
    case 3: lcd.print("Balance: "); lcd.print(balanceVal); break;
  }
  lcd.setCursor(0, 1);
  lcd.print("Mode: ");
  switch (mode) {
    case 0: lcd.print("VOL"); break;
    case 1: lcd.print("BASS"); break;
    case 2: lcd.print("TREBLE"); break;
    case 3: lcd.print("BAL"); break;
  }
  lcd.print(" In:"); lcd.print(inputSel + 1);
}
