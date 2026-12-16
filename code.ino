#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Flex pins
int f1 = 34, f2 = 35, f3 = 32, f4 = 33, f5 = 25;
int buzzer = 27;

// ===== CALIBRATED THRESHOLDS =====
int t1 = 3280;
int t2 = 3235;
int t3 = 3263;
int t4 = 3898;
int t5 = 3950;

// Stability
String prevGesture = "";
int stableCount = 0;

// Modes
enum Mode {ALPHA, NUMBER, SIGN};
Mode currentMode = ALPHA;

bool fistLock = false;
bool signLock = false;

// Emergency
bool emergencyActive = false;

void setup() {
  Serial.begin(115200);
  SerialBT.begin("SmartGlove");

  lcd.init();
  lcd.backlight();
  pinMode(buzzer, OUTPUT);

  lcd.setCursor(0,0);
  lcd.print("Smart Glove");
  delay(2000);
  lcd.clear();
}

void loop() {

  // Read sensors
  int v1 = analogRead(f1);
  int v2 = analogRead(f2);
  int v3 = analogRead(f3);
  int v4 = analogRead(f4);
  int v5 = analogRead(f5);

  // Bend detection
  int b1 = (v1 > t1);
  int b2 = (v2 > t2);
  int b3 = (v3 > t3);
  int b4 = (v4 > t4);
  int b5 = (v5 > t5);

  int value = b1*16 + b2*8 + b3*4 + b4*2 + b5;

  // =========================
  // MODE CONTROL
  // =========================

  // Open hand → ALPHA
  if(value == 0 && !fistLock){
    currentMode = ALPHA;
    show("ALPHA MODE");
    delay(800);
  }

  // Fist → NUMBER (locked)
  if(value == 31 && !fistLock){
    currentMode = NUMBER;
    fistLock = true;
    show("NUMBER MODE");
    delay(800);
  }

  // Unlock when open
  if(value == 0 && fistLock){
    fistLock = false;
  }

  // SIGN MODE (thumb + pinky)
  if(b1==1 && b5==1 && b2==0 && b3==0 && b4==0){
    currentMode = SIGN;
    signLock = true;
    show("SIGN MODE");
    delay(800);
  }

  if(value == 0 && signLock){
    signLock = false;
  }

  // =========================
  // EMERGENCY
  // =========================
  if(b1==1 && b2==1 && b3==1 && b4==0 && b5==1){
    emergencyActive = true;
    show("EMERGENCY");

    while(emergencyActive){
      digitalWrite(buzzer, HIGH);
      delay(300);
      digitalWrite(buzzer, LOW);
      delay(300);

      // Stop when hand opens
      if(analogRead(f1)<t1 && analogRead(f2)<t2 &&
         analogRead(f3)<t3 && analogRead(f4)<t4 &&
         analogRead(f5)<t5){
        emergencyActive = false;
      }
    }
  }

  // =========================
  // GESTURE OUTPUT
  // =========================

  String gesture = "";

  // ALPHABET
  if(currentMode == ALPHA){
    if(value <= 25){
      gesture = String(char('A' + value));
    }
  }

  // NUMBER
  else if(currentMode == NUMBER){
    if(value <= 9){
      gesture = String(value);
    }
  }

  // SIGN WORDS
  else if(currentMode == SIGN){

    if(b1==1 && b5==1 && b2==0 && b3==0 && b4==0)
      gesture = "HI";

    else if(b1==1 && b2==1 && b5==1 && b3==0 && b4==0)
      gesture = "FOOD";

    else if(b1==1 && b3==1 && b5==1 && b2==0 && b4==0)
      gesture = "WATER";

    else if(b1==1 && b4==1 && b5==1 && b2==0 && b3==0)
      gesture = "WASHROOM";
  }

  detectStable(gesture);

  delay(200);
}

// =========================
// STABILITY
// =========================
void detectStable(String current){
  if(current == prevGesture){
    stableCount++;
  } else {
    stableCount = 0;
    prevGesture = current;
  }

  if(stableCount >= 2 && current != ""){
    show(current);
    stableCount = 0;
  }
}

// =========================
// OUTPUT + VOICE
// =========================
void show(String text){
  static String last = "";
  if(text == last) return;

  last = text;

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Output:");
  lcd.setCursor(0,1);
  lcd.print(text);

  // Voice sentences
  String speakText = "";

  if(text == "HI") speakText = "Hello";
  else if(text == "FOOD") speakText = "I need food";
  else if(text == "WATER") speakText = "I need water";
  else if(text == "WASHROOM") speakText = "I need washroom";
  else if(text == "EMERGENCY") speakText = "Emergency help needed";
  else speakText = text;

  SerialBT.println(speakText);

  // Buzzer
  if(text != "EMERGENCY"){
    digitalWrite(buzzer, HIGH);
    delay(100);
    digitalWrite(buzzer, LOW);
  }
}

