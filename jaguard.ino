#include "BluetoothSerial.h"
#include <TinyGPSPlus.h>

BluetoothSerial SerialBT;
TinyGPSPlus gps;

int buzzerPin = 21;
int buttonPin = 4;
int greenLedPin = 17;
int redLedPin = 18;

// Configurações do botão
const unsigned long longPressThreshold = 2000;
const unsigned long shortActionDuration = 1000;
const unsigned long debounceDelay = 50;

int lastReading = HIGH;
int stableState = HIGH;
unsigned long lastDebounceTime = 0;

bool buttonHeld = false;
unsigned long pressStart = 0;
bool longTriggered = false;

bool shortActive = false;
unsigned long shortStart = 0;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  pinMode(greenLedPin, OUTPUT);
  pinMode(redLedPin, OUTPUT);

  digitalWrite(buzzerPin, LOW);
  digitalWrite(greenLedPin, LOW);
  digitalWrite(redLedPin, LOW);

  Serial.begin(115200);
  SerialBT.begin("Jaguard");
  Serial.println("Bluetooth iniciando. Aguardando conexão...");

  // Inicia comunicação com o módulo GPS
  Serial2.begin(9600, SERIAL_8N1, 16, 17); // RX=16, TX=17
  Serial.println("GPS iniciado. Aguardando sinal...");
}

void loop() {
  // Atualiza dados do GPS constantemente
  while (Serial2.available() > 0) {
    gps.encode(Serial2.read());
  }

  int reading = digitalRead(buttonPin);

  if (reading != lastReading) {
    lastDebounceTime = millis();
    lastReading = reading;
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableState) {
      stableState = reading;

      if (stableState == LOW) {
        buttonHeld = true;
        pressStart = millis();
        longTriggered = false;
      } else {
        if (!longTriggered) {
          shortActive = true;
          shortStart = millis();

          digitalWrite(greenLedPin, HIGH);
          digitalWrite(buzzerPin, HIGH);
          digitalWrite(redLedPin, LOW);

          // Obtém localização do GPS
          if (gps.location.isValid()) {
            float latitude = gps.location.lat();
            float longitude = gps.location.lng();

            SerialBT.print("Localização enviada: ");
            SerialBT.print("Lat: ");
            SerialBT.print(latitude, 6);
            SerialBT.print(", Lng: ");
            SerialBT.println(longitude, 6);
            SerialBT.println("Chamado realizado, as autoridades estão a caminho");

            Serial.println("Chamado realizado, as autoridades estão a caminho");
            Serial.print("Lat: "); Serial.println(latitude, 6);
            Serial.print("Lng: "); Serial.println(longitude, 6);
          } else {
            SerialBT.println("Sinal GPS indisponível. Tente novamente.");
            Serial.println("Sinal GPS indisponível. Aguardando fix...");
          }
        }

        buttonHeld = false;
        longTriggered = false;
        digitalWrite(redLedPin, LOW);
      }
    }
  }

  // Ação de cancelamento (long press)
  if (buttonHeld && !longTriggered) {
    if (millis() - pressStart >= longPressThreshold) {
      longTriggered = true;
      digitalWrite(greenLedPin, LOW);
      digitalWrite(buzzerPin, LOW);
      digitalWrite(redLedPin, HIGH);

      SerialBT.println("O chamado foi cancelado");
      Serial.println("O chamado foi cancelado");

      shortActive = false;
    }
  }

  // Desativa o buzzer e LED verde após tempo curto
  if (shortActive) {
    if (millis() - shortStart >= shortActionDuration) {
      shortActive = false;
      digitalWrite(greenLedPin, LOW);
      digitalWrite(buzzerPin, LOW);
    }
  }
}