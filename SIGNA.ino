#include <Servo.h>

// ===== Pins =====
const int potSN = A0;       // controls servo
const int potEmerg = A1;    // triggers buzzer + SOS LED
const int LDRpin = A3;

const int servoPin = 3;
const int buttonOn = 4;
const int buttonOff = 5;
const int buttonUltrasonic = 2;

const int buzzerPin = 8;

const int trigPin = 9;
const int echoPin = 10;

const int ledSOS = 6;
const int ledBatteryHigh = 13;
const int ledBatteryMedium = 11;
const int ledBatteryLow = 12;

// ===== States =====
bool systemActive = false;
bool servoActive = false;
bool ultrasonicActive = false;
bool ldrActive = false;
bool emergActive = false;

bool lastButtonOn = HIGH;
bool lastButtonOff = HIGH;
bool lastButtonUltra = HIGH;

int currentAngle = 90; // servo centered

Servo myServo;

// ===== Setup =====
void setup() {
  Serial.begin(9600);

  pinMode(buttonOn, INPUT_PULLUP);
  pinMode(buttonOff, INPUT_PULLUP);
  pinMode(buttonUltrasonic, INPUT_PULLUP);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledSOS, OUTPUT);
  pinMode(ledBatteryHigh, OUTPUT);
  pinMode(ledBatteryMedium, OUTPUT);
  pinMode(ledBatteryLow, OUTPUT);

  myServo.attach(servoPin);
  myServo.write(currentAngle);

  Serial.println("System OFF. Press ON to start!");
}

// ===== Loop =====
void loop() {
  bool stateButtonOn = digitalRead(buttonOn);
  bool stateButtonOff = digitalRead(buttonOff);
  bool stateButtonUltra = digitalRead(buttonUltrasonic);

  // ON Button
  if (lastButtonOn == HIGH && stateButtonOn == LOW && !systemActive) {
    systemActive = true;
    Serial.println("System ON!");
    playOnMusic();         
  } else if (lastButtonOn == HIGH && stateButtonOn == LOW && systemActive) {
    activateLDR();
  }
  lastButtonOn = stateButtonOn;

  // OFF Button
  if (lastButtonOff == HIGH && stateButtonOff == LOW && systemActive) {
    systemActive = false;
    ultrasonicActive = false;
    servoActive = false;
    ldrActive = false;
    emergActive = false;
    myServo.write(0); // Servo back to 0
    Serial.println("System OFF!");
    playOffMusic();
    digitalWrite(ledSOS, LOW);
    noTone(buzzerPin);
  }
  lastButtonOff = stateButtonOff;

  if (!systemActive) return;

  // ===== Servo controlled by potSN =====
  int valuePotSN = analogRead(potSN);
  int targetAngle = map(valuePotSN, 0, 1023, 0, 180);

  if (currentAngle < targetAngle) currentAngle++;
  else if (currentAngle > targetAngle) currentAngle--;

  myServo.write(currentAngle);

  // ===== Emergency Potentiometer (LED SOS + Buzzer) =====
  int valueEmerg = analogRead(potEmerg);
  if (valueEmerg > 1000 && !emergActive) {
    emergActive = true;
    Serial.println("Emergency triggered!");
    digitalWrite(ledSOS, HIGH);
    playEmergMusicContinuous();
  } else if (valueEmerg < 50 && emergActive) {
    emergActive = false;
    digitalWrite(ledSOS, LOW);
    noTone(buzzerPin);
  }

  // ===== Ultrasonic button ON/OFF =====
  if (lastButtonUltra == HIGH && stateButtonUltra == LOW) {
    ultrasonicActive = !ultrasonicActive;
    if (ultrasonicActive) {
      Serial.println("Ultrasonic ON!");
      playUltraOnMusic();
    } else {
      Serial.println("Ultrasonic OFF!");
      playUltraOffMusic();
      noTone(buzzerPin);
    }
  }
  lastButtonUltra = stateButtonUltra;

  // ===== Ultrasonic =====
  if (ultrasonicActive) {
    long duration, distance;
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    duration = pulseIn(echoPin, HIGH);
    distance = duration * 0.034 / 2;

    int beepDuration = map(distance, 0, 100, 50, 500); // ms
    tone(buzzerPin, 1000, beepDuration);
    delay(beepDuration + 10);
    noTone(buzzerPin);
  }

  // ===== Battery LEDs blinking =====
  static unsigned long lastLED = 0;
  if (millis() - lastLED > 10000) { 
    digitalWrite(ledBatteryHigh, HIGH);
    digitalWrite(ledBatteryMedium, HIGH);
    digitalWrite(ledBatteryLow, HIGH);
    delay(200);
    digitalWrite(ledBatteryHigh, LOW);
    digitalWrite(ledBatteryMedium, LOW);
    digitalWrite(ledBatteryLow, LOW);
    lastLED = millis();
  }
}

// ===== Functions =====
void playOnMusic() {
  int melody[] = {392,392,330,294,392,330,294,392};
  int durations[] = {100,100,100,100,100,100,100,200};
  for(int i=0;i<8;i++){
    tone(buzzerPin, melody[i], durations[i]);
    delay(durations[i]*1.2);
    noTone(buzzerPin);
  }
}

void playOffMusic() {
  int melody[] = {494,294,349,330,294,494,440,494};
  int durations[] = {100,100,100,100,100,100,100,200};
  for(int i=0;i<8;i++){
    tone(buzzerPin, melody[i], durations[i]);
    delay(durations[i]*1.2);
    noTone(buzzerPin);
  }
}

void playEmergMusicContinuous() {
  // Simple siren: alternates tone while A1 is active
  while (emergActive) {
    tone(buzzerPin, 800, 200);
    delay(200);
    tone(buzzerPin, 1000, 200);
    delay(200);
    // update potentiometer reading inside the loop
    int valueEmerg = analogRead(potEmerg);
    if (valueEmerg < 50) {
      emergActive = false;
      digitalWrite(ledSOS, LOW);
      noTone(buzzerPin);
      break;
    }
  }
}

void playUltraOnMusic() {
  tone(buzzerPin, 800, 300);
  delay(300);
  noTone(buzzerPin);
}

void playUltraOffMusic() {
  tone(buzzerPin, 600, 300);
  delay(300);
  noTone(buzzerPin);
}

void activateLDR() {
  ldrActive = true;
  int readings = 0;
  int lightSum = 0;
  unsigned long start = millis();
  Serial.println("LDR mode ON, collecting data...");

  while (millis() - start < 3500) {
    int valueLDR = analogRead(LDRpin);
    lightSum += valueLDR;
    readings++;
    tone(buzzerPin, 200, 50);
    delay(50);
    noTone(buzzerPin);
  }

  int avgLDR = lightSum / readings;
  Serial.print("LDR average: "); Serial.println(avgLDR);

  if (avgLDR > 150) { 
    Serial.println("High brightness!");
    tone(buzzerPin, 1000, 500);
    delay(500);
    noTone(buzzerPin);
  } else {
    Serial.println("Low brightness!");
    for (int i = 0; i < 3; i++) {
      tone(buzzerPin, 600, 200);
      delay(200);
      noTone(buzzerPin);
      delay(100);
    }
  }
  ldrActive = false;
}
