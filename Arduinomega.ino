#include <Servo.h>

// Sensor- und Servo-Pins
const int trigPin = 2;
const int echoPin = 3;
const int servoPin = 9;

// LINKS Motor Pins (1. L298N) (Zuvor: SOL_IN1, SOL_IN2, SOL_ENA)
const int LINKS_IN1 = 30;
const int LINKS_IN2 = 31;
const int LINKS_ENA = 6; 

// RECHTS Motor Pins (2. L298N) (Zuvor: SAG_IN1, SAG_IN2, SAG_ENA)
const int RECHTS_IN1 = 34;
const int RECHTS_IN2 = 35;
const int RECHTS_ENB = 5; 

Servo ruderServo; // Zuvor: dumenServo
unsigned long vorherigeZeit = 0;
const long intervall = 250; // Telemetrie-Intervall (ms)

// Unabhängige Geschwindigkeitsvariablen für Motoren
int linksMotorGeschwindigkeit = 150; 
int rechtsMotorGeschwindigkeit = 150;
String motorRichtung = "STOP";

void setup() {
  Serial.begin(9600); // Kommunikation mit ESP8266
  
  pinMode(trigPin, OUTPUT); 
  pinMode(echoPin, INPUT);
  
  pinMode(LINKS_IN1, OUTPUT); pinMode(LINKS_IN2, OUTPUT); pinMode(LINKS_ENA, OUTPUT);
  pinMode(RECHTS_IN1, OUTPUT); pinMode(RECHTS_IN2, OUTPUT); pinMode(RECHTS_ENB, OUTPUT);
  
  ruderServo.attach(servoPin); 
  ruderServo.write(0); 
  stoppeMotoren(); 
}

void loop() {
  unsigned long aktuelleZeit = millis();

  // 1. ASYNCHRONIE TELEMETRIE: Distanz messen und an ESP senden
  if (aktuelleZeit - vorherigeZeit >= intervall) {
    vorherigeZeit = aktuelleZeit;
    long dauer, entfernung;
    digitalWrite(trigPin, LOW); delayMicroseconds(2);
    digitalWrite(trigPin, HIGH); delayMicroseconds(10); digitalWrite(trigPin, LOW);
    
    dauer = pulseIn(echoPin, HIGH, 6000); 
    
    if (dauer > 0) { 
      entfernung = (dauer / 2) / 29.1;
      if (entfernung > 2 && entfernung < 400) { 
        Serial.println("D:" + String(entfernung)); 
      }
    } else {
      Serial.println("D:999"); 
    }
  }

  // 2. BEFEHLSHANDLER: Eingehende serielle Befehle verarbeiten (Als String von ESP8266)
  if (Serial.available()) {
    String eingabeString = Serial.readStringUntil('\n');
    eingabeString.trim();
    if (eingabeString.length() == 0) return;
    
    // Servo-Steuerung
    if (eingabeString == "SERVO_AC") { ruderServo.write(90); } 
    else if (eingabeString == "SERVO_KAPAT") { ruderServo.write(0); }
    
    // Richtungslogik
    else if (eingabeString == "M_FORWARD") { motorRichtung = "FORWARD"; aktualisiereMotorRichtung(); }
    else if (eingabeString == "M_BACKWARD") { motorRichtung = "BACKWARD"; aktualisiereMotorRichtung(); }
    else if (eingabeString == "M_STOP") { motorRichtung = "STOP"; stoppeMotoren(); }
    
    // Linke Motorgeschwindigkeit regeln
    else if (eingabeString.startsWith("L:")) {
      linksMotorGeschwindigkeit = eingabeString.substring(2).toInt();
      aktualisiereMotorRichtung();
      Serial.println("L_FB:" + String(linksMotorGeschwindigkeit)); 
    }
    // Rechte Motorgeschwindigkeit regeln
    else if (eingabeString.startsWith("R:")) {
      rechtsMotorGeschwindigkeit = eingabeString.substring(2).toInt();
      aktualisiereMotorRichtung();
      Serial.println("R_FB:" + String(rechtsMotorGeschwindigkeit)); 
    }
  }
}

void stoppeMotoren() {
  digitalWrite(LINKS_IN1, LOW); digitalWrite(LINKS_IN2, LOW); analogWrite(LINKS_ENA, 0);
  digitalWrite(RECHTS_IN1, LOW); digitalWrite(RECHTS_IN2, LOW); analogWrite(RECHTS_ENB, 0);
}

void aktualisiereMotorRichtung() { 
  if (motorRichtung == "STOP") {
    stoppeMotoren();
    return;
  }

  if (motorRichtung == "FORWARD") { 
    digitalWrite(LINKS_IN1, HIGH); digitalWrite(LINKS_IN2, LOW); 
    digitalWrite(RECHTS_IN1, HIGH); digitalWrite(RECHTS_IN2, LOW); 
  } 
  else if (motorRichtung == "BACKWARD") { 
    digitalWrite(LINKS_IN1, LOW); digitalWrite(LINKS_IN2, HIGH); 
    digitalWrite(RECHTS_IN1, LOW); digitalWrite(RECHTS_IN2, HIGH); 
  } 

  analogWrite(LINKS_ENA, linksMotorGeschwindigkeit);
  analogWrite(RECHTS_ENB, rechtsMotorGeschwindigkeit);
}