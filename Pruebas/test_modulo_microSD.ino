
/*
============================================================
       TEST MICROSD - ESP32-S3
       SIMULACION DE PARTIDO DE PADEL
============================================================
  Lunes 7/12/2026 21:10 (sin observaciones)
FUNCIONES:
  1. Inicializa microSD por SPI.
  2. Simula un partido de padel.
  3. Registra puntos, correcciones, games y sets.
  4. Genera un archivo JSON.
  5. Lee el archivo guardado.
  6. Verifica la integridad basica del registro.

ARCHIVO:
  /PARTIDOS/partido_test_001.json

LIBRERIA:
  ArduinoJson 7.x
============================================================
*/

#include <SPI.h>
#include <SD.h>
#include <ArduinoJson.h>

// ==========================================================
// CONFIGURACION SPI
// ==========================================================

#define SD_CS    38
#define SD_SCK   1
#define SD_MOSI  2
#define SD_MISO  3
#define SD_FREQ  4000000

SPIClass spiSD(FSPI);

// ==========================================================
// ARCHIVO
// ==========================================================

const char* DIRECTORIO = "/PARTIDOS";
const char* ARCHIVO = "/PARTIDOS/partido_test_001.json";

// ==========================================================
// VARIABLES DEL PARTIDO SIMULADO
// ==========================================================

int puntosA = 0;
int puntosB = 0;

int gamesA = 0;
int gamesB = 0;

int setsA = 0;
int setsB = 0;

int numeroSet = 1;
int numeroGame = 1;

int totalEventos = 0;

// ==========================================================
// ESTRUCTURA DE EVENTOS
// ==========================================================

struct Evento {

  int id;
  String tipo;
  String equipo;
  String origen;

  int puntosA;
  int puntosB;

  int gameA;
  int gameB;

  int setA;
  int setB;

  String descripcion;
};

const int MAX_EVENTOS = 100;

Evento eventos[MAX_EVENTOS];

// ==========================================================
// REGISTRO DE EVENTOS
// ==========================================================

void registrarEvento(
  String tipo,
  String equipo,
  String origen,
  String descripcion
) {

  if (totalEventos >= MAX_EVENTOS) {
    Serial.println("ERROR: Limite de eventos alcanzado");
    return;
  }

  Evento &e = eventos[totalEventos];

  e.id = totalEventos + 1;
  e.tipo = tipo;
  e.equipo = equipo;
  e.origen = origen;

  e.puntosA = puntosA;
  e.puntosB = puntosB;

  e.gameA = gamesA;
  e.gameB = gamesB;

  e.setA = setsA;
  e.setB = setsB;

  e.descripcion = descripcion;

  totalEventos++;

  Serial.print("Evento registrado: ");
  Serial.println(descripcion);
}

// ==========================================================
// SUMAR PUNTO
// ==========================================================

void sumarPunto(String equipo, String origen) {

  if (equipo == "A") {
    puntosA++;
  } else {
    puntosB++;
  }

  registrarEvento(
    "SUMA_PUNTO",
    equipo,
    origen,
    "Punto sumado al equipo " + equipo
  );
}

// ==========================================================
// RESTAR PUNTO
// ==========================================================

void restarPunto(String equipo, String origen) {

  if (equipo == "A" && puntosA > 0) {
    puntosA--;
  }

  else if (equipo == "B" && puntosB > 0) {
    puntosB--;
  }

  else {
    Serial.println("No se puede restar el punto");
    return;
  }

  registrarEvento(
    "RESTA_PUNTO",
    equipo,
    origen,
    "Correccion de punto del equipo " + equipo
  );
}

// ==========================================================
// GANAR GAME (SIMULACION)
// ==========================================================

void ganarGame(String equipo) {

  if (equipo == "A") {
    gamesA++;
  } else {
    gamesB++;
  }

  registrarEvento(
    "FIN_GAME",
    equipo,
    "SISTEMA",
    "Game ganado por equipo " + equipo
  );

  puntosA = 0;
  puntosB = 0;

  numeroGame++;
}

// ==========================================================
// GANAR SET (SIMULACION)
// ==========================================================

void ganarSet(String equipo) {

  if (equipo == "A") {
    setsA++;
  } else {
    setsB++;
  }

  registrarEvento(
    "FIN_SET",
    equipo,
    "SISTEMA",
    "Set ganado por equipo " + equipo
  );

  gamesA = 0;
  gamesB = 0;

  puntosA = 0;
  puntosB = 0;

  numeroSet++;
  numeroGame = 1;
}

// ==========================================================
// SIMULAR PARTIDO
// ==========================================================

void simularPartido() {

  Serial.println("\n================================");
  Serial.println("      SIMULANDO PARTIDO PADEL");
  Serial.println("================================");

  // --------------------------------------------------------
  // SET 1: GANA EQUIPO A 6-3
  // --------------------------------------------------------

  numeroSet = 1;

  ganarGame("A");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");

  // Simular eventos reales de puntos
  sumarPunto("A", "INFRARROJO");
  sumarPunto("B", "RF_433MHZ");
  sumarPunto("B", "PULSADOR");
  restarPunto("B", "PULSADOR");

  // Completar games restantes del set
  ganarGame("A");
  ganarGame("A");
  ganarGame("B");
  ganarGame("B");
  ganarGame("A");

  ganarSet("A");

  // --------------------------------------------------------
  // SET 2: GANA EQUIPO B 6-4
  // --------------------------------------------------------

  numeroSet = 2;

  ganarGame("B");
  ganarGame("A");
  ganarGame("B");
  ganarGame("B");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");
  ganarGame("B");

  ganarGame("B");

  ganarSet("B");

  // --------------------------------------------------------
  // SET 3: GANA EQUIPO A 6-2
  // --------------------------------------------------------

  numeroSet = 3;

  ganarGame("A");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");
  ganarGame("A");
  ganarGame("B");
  ganarGame("A");
  ganarGame("A");

  ganarGame("A");

  ganarSet("A");

  Serial.println("\nPARTIDO FINALIZADO");

  Serial.print("Resultado sets: ");
  Serial.print(setsA);
  Serial.print(" - ");
  Serial.println(setsB);
}

// ==========================================================
// GUARDAR JSON EN MICROSD
// ==========================================================

bool guardarJSON() {

  Serial.println("\n================================");
  Serial.println("       GUARDANDO JSON");
  Serial.println("================================");

  JsonDocument doc;

  // Informacion general
  doc["partido_id"] = 1;
  doc["modalidad"] = "SETS";
  doc["estado"] = "FINALIZADO";

  doc["fecha"] = "2026-12-07";
  doc["hora"] = "07:00:00";

  // Resultado final
  JsonObject resultado = doc["resultado"].to<JsonObject>();

  resultado["sets_A"] = setsA;
  resultado["sets_B"] = setsB;

  resultado["games_A_ultimo_set"] = 0;
  resultado["games_B_ultimo_set"] = 0;

  // Eventos
  JsonArray listaEventos = doc["eventos"].to<JsonArray>();

  for (int i = 0; i < totalEventos; i++) {

    JsonObject evento = listaEventos.add<JsonObject>();

    evento["id"] = eventos[i].id;
    evento["tipo"] = eventos[i].tipo;
    evento["equipo"] = eventos[i].equipo;
    evento["origen"] = eventos[i].origen;

    evento["puntos_A"] = eventos[i].puntosA;
    evento["puntos_B"] = eventos[i].puntosB;

    evento["games_A"] = eventos[i].gameA;
    evento["games_B"] = eventos[i].gameB;

    evento["sets_A"] = eventos[i].setA;
    evento["sets_B"] = eventos[i].setB;

    evento["descripcion"] = eventos[i].descripcion;
  }

  // Eliminar archivo anterior si existe
  if (SD.exists(ARCHIVO)) {
    SD.remove(ARCHIVO);
  }

  File file = SD.open(ARCHIVO, FILE_WRITE);

  if (!file) {
    Serial.println("ERROR: No se pudo crear el JSON");
    return false;
  }

  // Escribir JSON directamente en la SD
  size_t bytes = serializeJsonPretty(doc, file);

  file.flush();
  file.close();

  Serial.print("Bytes escritos: ");
  Serial.println(bytes);

  if (bytes == 0) {
    Serial.println("ERROR: Escritura vacia");
    return false;
  }

  Serial.println("JSON guardado correctamente");

  return true;
}

// ==========================================================
// LEER JSON DESDE MICROSD
// ==========================================================

bool leerJSON() {

  Serial.println("\n================================");
  Serial.println("       LEYENDO JSON");
  Serial.println("================================");

  File file = SD.open(ARCHIVO, FILE_READ);

  if (!file) {
    Serial.println("ERROR: No se pudo abrir el JSON");
    return false;
  }

  if (file.size() == 0) {
    Serial.println("ERROR: Archivo vacio");
    file.close();
    return false;
  }

  // Mostrar contenido original
  Serial.println("\nCONTENIDO DEL ARCHIVO:");
  Serial.println("--------------------------------");

  while (file.available()) {
    Serial.write(file.read());
  }

  Serial.println("\n--------------------------------");

  file.close();

  // Volver a abrir para comprobar estructura JSON
  File verifyFile = SD.open(ARCHIVO, FILE_READ);

  if (!verifyFile) {
    return false;
  }

  JsonDocument doc;

  DeserializationError error = deserializeJson(doc, verifyFile);

  verifyFile.close();

  if (error) {
    Serial.print("ERROR JSON: ");
    Serial.println(error.c_str());
    return false;
  }

  Serial.println("\nJSON valido!");

  // Verificar datos
  if (doc["partido_id"] != 1 ||
      doc["estado"] != "FINALIZADO" ||
      doc["resultado"]["sets_A"] != 2 ||
      doc["resultado"]["sets_B"] != 1) {

    Serial.println("ERROR: Los datos no coinciden");
    return false;
  }

  JsonArray eventosLeidos = doc["eventos"].as<JsonArray>();

  if (eventosLeidos.size() != totalEventos) {
    Serial.println("ERROR: Numero de eventos incorrecto");
    return false;
  }

  Serial.print("Eventos recuperados: ");
  Serial.println(eventosLeidos.size());

  Serial.println("Verificacion de datos exitosa!");

  return true;
}

// ==========================================================
// SETUP
// ==========================================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println("\n================================");
  Serial.println(" TEST MICROSD ESP32-S3");
  Serial.println(" SIMULACION DE PARTIDO PADEL");
  Serial.println("================================");

  // Inicializar SPI
  Serial.println("\nInicializando microSD...");

  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  pinMode(SD_MISO, INPUT_PULLUP);

  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  if (!SD.begin(SD_CS, spiSD, SD_FREQ)) {
    Serial.println("ERROR: No se detecta la microSD");
    return;
  }

  Serial.println("microSD detectada correctamente");

  Serial.print("Capacidad: ");
  Serial.print(SD.cardSize() / (1024 * 1024));
  Serial.println(" MB");

  // Crear directorio
  if (!SD.exists(DIRECTORIO)) {

    if (SD.mkdir(DIRECTORIO)) {
      Serial.println("Directorio PARTIDOS creado");
    } else {
      Serial.println("ERROR creando directorio");
      return;
    }

  } else {
    Serial.println("Directorio PARTIDOS existente");
  }

  // Simular partido
  simularPartido();

  // Guardar JSON
  bool escritura = guardarJSON();

  if (!escritura) {
    Serial.println("FALLO EN ESCRITURA");
    return;
  }

  // Leer JSON
  bool lectura = leerJSON();

  // Resultado final
  Serial.println("\n================================");

  if (escritura && lectura) {
    Serial.println(" PRUEBA COMPLETADA CON EXITO");
    Serial.println(" ESCRITURA: OK");
    Serial.println(" LECTURA: OK");
    Serial.println(" VERIFICACION: OK");
  } else {
    Serial.println(" ERROR EN LA PRUEBA");
  }

  Serial.println("================================");
}

// ==========================================================
// LOOP
// ==========================================================

void loop() {

}
