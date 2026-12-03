/*
  ======== TEST DE SENSORES E18-D80NK - ESP32-S3 ========
  Salida de colector abierto con transistor:
  - Sin detección : LOW  (0V)
  - Con detección : HIGH (3.3V)
  Jueves 3/12/2026 18:48 - APROBADA (sin observaciones)
*/

const int SENSOR_1_PIN = 13;
const int SENSOR_2_PIN = 14;

int estadoAnt1 = -1;
int estadoAnt2 = -1;

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(SENSOR_1_PIN, INPUT);
  pinMode(SENSOR_2_PIN, INPUT);

  Serial.println("=== TEST SENSORES E18-D80NK ===");
  Serial.println("Esperando cambios en GPIO 13 y GPIO 14...");
}

void loop() {
  int lectura1 = digitalRead(SENSOR_1_PIN);
  int lectura2 = digitalRead(SENSOR_2_PIN);

  if (lectura1 != estadoAnt1) {
    estadoAnt1 = lectura1;
    if (lectura1 == HIGH) {
      Serial.println("[Sensor 1 - GPIO 13] OBJETO DETECTADO (HIGH)");
    } else {
      Serial.println("[Sensor 1 - GPIO 13] Libre (LOW)");
    }
  }

  if (lectura2 != estadoAnt2) {
    estadoAnt2 = lectura2;
    if (lectura2 == HIGH) {
      Serial.println("[Sensor 2 - GPIO 14] OBJETO DETECTADO (HIGH)");
    } else {
      Serial.println("[Sensor 2 - GPIO 14] Libre (LOW)");
    }
  }

  delay(20); // Pequeña pausa antirebote / estabilidad
}