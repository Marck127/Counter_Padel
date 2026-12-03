/*
  ======== TEST DE CONTROL RF 433MHz - ESP32-S3 ========
  Jueves 3/12/2026 19:42 - APROBADA (observaciones: A=D3,B=D1,C=VT,D=D2)
*/

const int RF_A_PIN = 41;
const int RF_B_PIN = 39;
const int RF_C_PIN = 42;
const int RF_D_PIN = 40;

int previous[4] = {0, 0, 0, 0};

const int RF_PINS[4] = {
  RF_A_PIN, RF_B_PIN, RF_C_PIN, RF_D_PIN
};

const char* BUTTONS[4] = {"A", "B", "C", "D"};

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < 4; i++) {
    pinMode(RF_PINS[i], INPUT);
  }

  Serial.println("=== TEST CONTROL RF 433 MHz ===");
}

void loop() {

  for (int i = 0; i < 4; i++) {

    int state = digitalRead(RF_PINS[i]);

    if (state == HIGH && previous[i] == LOW) {
      Serial.print("BOTON PRESIONADO: ");
      Serial.println(BUTTONS[i]);
    }

    previous[i] = state;
  }

  delay(5);
}