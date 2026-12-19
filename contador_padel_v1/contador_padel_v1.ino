/*
  ============================================================
       MARCADOR DE PADEL - ESP32-S3 N16R8
       Panel HUB75 + Control RF 433MHz + 2 sensores E18-D80NK
       + microSD (registro JSON de partidos)
  ============================================================
  Equipo A: AZUL | Equipo B: VERDE | Panel: T = Tie-Break, S = Super-Tie-Break

  CONTROL RF (A,B,C,D)
    Pregunta MODO     : A=0 Oro | B=1 Ventaja | C=2 Star Point | D=3 Star Point corto
    Pregunta 3er SET  : A=Tercer set normal | B=Super-Tie-Break
    Partido terminado : A = nuevo partido
    En juego          : A=+A | B=+B | C=-A | D=-B
    Siempre           : 2xA = UNDO (1 nivel) | 2xB = REINICIAR

  SENSORES (se evalua al SOLTAR, segun el tiempo marcado)
    1 s (1-3 s) : sumar punto (S1=A, S2=B) | en pregunta 3er set: S1=normal, S2=STB
                  | partido terminado: nuevo partido
    3 s (3-5 s) : restar punto (S1=A, S2=B)
    5 s (5-7 s) : UNDO (cualquiera)
    7 s o mas   : REINICIAR (cualquiera)
    Mientras se mantiene, aparecen puntos en el cuadrado de marcado de diferentes colores
    por cada acción.

  PULSADORES FISICOS (a GND): 0=Oro 1=Ventaja 2=Star Point 3=Star Point corto
    (solo en la pregunta MODO)

  TIMEOUTS: 10 s sin respuesta -> MODO = Ventaja | 3er set = normal (SIN STB)

  REGISTRO: /PARTIDOS/partido_001.json, 002, ... (nunca sobreescribe;
            al encender continua con el siguiente numero).
  LIBRERIAS: ESP32-HUB75-MatrixPanel-I2S-DMA, Adafruit_GFX, ArduinoJson 7.x
  ============================================================
*/

#include <Adafruit_GFX.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <SPI.h>
#include <SD.h>
#include <ArduinoJson.h>
#include <time.h>
#include <esp_timer.h>

#define DEBUG 0   // 1 = mensajes por Serial (solo para depurar)
#if DEBUG
  #define LOG(...) Serial.printf(__VA_ARGS__)
#else
  #define LOG(...)
#endif

// ============================================================
// MODULO 1: HARDWARE
// ============================================================

// --- Panel HUB75 ---
#define R1_PIN  4
#define G1_PIN  5
#define B1_PIN  6
#define R2_PIN  7
#define G2_PIN  15
#define B2_PIN  16
#define A_PIN   17
#define B_PIN   18
#define C_PIN   8
#define D_PIN   -1
#define E_PIN   -1
#define CLK_PIN 10
#define OE_PIN  11
#define LAT_PIN 12
#define DMA_RES_X 64
#define DMA_RES_Y 16
#define DMA_CHAIN 2

// --- microSD (SPI). Reubicado: antes chocaba con el panel (10,11,12) y el sensor 1 (13) ---
#define SD_CS    1
#define SD_SCK   2
#define SD_MOSI  42
#define SD_MISO  14
#define SD_FREQ  4000000

// --- Control RF (HIGH al presionar; salida DATA del receptor a 3.3 V) ---
const int RF_PINS[4] = {40, 38, 41, 39};   // A, B, C, D

// --- Sensores E18-D80NK (HIGH = objeto detectado) ---
const int SENSOR_PINS[2] = {9, 13};

// --- Pulsadores fisicos de modalidad (INPUT_PULLUP, a GND). Cambiar si hace falta ---
const int BTN_PINS[4] = {20, 21, 47, 48};   // 0, 1, 2, 3

// --- Tiempos ---
const unsigned long DEBOUNCE_MS = 40;
const unsigned long RF_DEBOUNCE_MS = 20;          // Filtro estable independiente para el receptor RF
const unsigned long DOBLE_CLICK_MS = 450;        // ventana para 2xA / 2xB del RF
const unsigned long TIMEOUT_PREGUNTA_MS = 10000;
const unsigned long T_SENSOR[4] = {1000, 3000, 5000, 7000};
const unsigned long DURACION_FEEDBACK_MS = 1000;

MatrixPanel_I2S_DMA *dma_display = nullptr;
int brilloActual = 120;

// ============================================================
// CLASE DE TRADUCCION DEL PANEL
// ============================================================

class PanelP10_2S : public Adafruit_GFX {
public:
  MatrixPanel_I2S_DMA *dma;

  PanelP10_2S(MatrixPanel_I2S_DMA *matrix) : Adafruit_GFX(32, 16), dma(matrix) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || x >= 32 || y < 0 || y >= 16) return;
    int dma_x = (31 - x) * 4 + ((y % 8) / 2);
    int scan_bit = 1 - (y % 2);
    int base_y = (y < 8) ? 8 : 0;
    for (int s = 0; s < 8; s += 2) {
      dma->drawPixel(dma_x, base_y + s + scan_bit, color);
    }
  }

  void clearScreen() { dma->clearScreen(); }
};

PanelP10_2S *pantalla = nullptr;

// ============================================================
// MODULO 2: COLORES
// ============================================================

uint16_t colorVerde, colorAzul, colorBlanco, colorAmarillo, colorCeleste, colorRojo, colorAzulOscuro;

// ============================================================
// MODULO 3: ESTADO DEL PARTIDO
// ============================================================

const int VALORES_PUNTOS[] = {0, 15, 30, 40};
const char* const MODOS_TXT[4] = {"PUNTO_DE_ORO", "VENTAJA", "STAR_POINT", "STAR_POINT_CORTO"};

int puntosEq[2] = {0, 0};
int gamesEq[2]  = {0, 0};
int setsEq[2]   = {0, 0};
int modoJuego = 1;
int starpoint = 0;
bool tiebreak = false;
bool superTiebreak = false;

bool partidoTerminado = false;
bool esperandoModo = true;
bool preguntandoSuperTB = false;
bool introModoActivo = false;                  // Pantalla de confirmacion del modo (3 s)
unsigned long inicioIntroModo = 0;
const unsigned long DURACION_INTRO_MODO_MS = 3000;
bool animarMensajeGanador = false;
int posicionScrollGanador = 32;
unsigned long ultimoScrollGanador = 0;
int ganador = -1;
unsigned long tPregunta = 0;

// Deshacer (1 nivel)
struct SnapshotPartido {
  int puntos[2], games[2], sets[2];
  int starpoint;
  bool tiebreak, superTiebreak;
};
SnapshotPartido estadoAnterior;
bool undoDisponible = false;

// Feedback no bloqueante (+ / -)
bool feedbackActivo = false;
int feedbackEquipo = -1;
char feedbackSigno = 0;
unsigned long feedbackInicio = 0;
int ultimoEquipoPunto = -1; // Último equipo que anotó: 0 = A, 1 = B.

const char* origenActual = "SISTEMA";
bool bloqueoFisico = false; // Para cuando se use la app

// ============================================================
// MODULO 4: FUENTE 4x6
// ============================================================

const uint8_t font4x6[10][6] = {
  {0b0110,0b1001,0b1001,0b1001,0b1001,0b0110},
  {0b0010,0b0110,0b0010,0b0010,0b0010,0b0111},
  {0b0110,0b1001,0b0001,0b0010,0b0100,0b1111},
  {0b1111,0b0001,0b0110,0b0001,0b1001,0b0110},
  {0b1001,0b1001,0b1001,0b1111,0b0001,0b0001},
  {0b1111,0b1000,0b1110,0b0001,0b1001,0b0110},
  {0b0110,0b1000,0b1110,0b1001,0b1001,0b0110},
  {0b1111,0b0001,0b0010,0b0100,0b0100,0b0100},
  {0b0110,0b1001,0b0110,0b1001,0b1001,0b0110},
  {0b0110,0b1001,0b1001,0b0111,0b0001,0b0110}
};

// ============================================================
// MODULO 5: RELOJ (sin RTC: hora de compilacion + millis, continua
// desde el ultimo registro guardado en la SD). Para hora real, reemplazar
// solo ahoraEpoch() por la lectura de un RTC (DS3231) o NTP.
// ============================================================

int64_t baseUs = 0;
time_t baseEpoch = 0;

time_t ahoraEpoch() { return baseEpoch + (time_t)((esp_timer_get_time() - baseUs) / 1000000LL); }

void formatoFecha(time_t t, char* fecha, char* hora) {   // fecha[11], hora[9]
  struct tm tm;
  localtime_r(&t, &tm);
  if (fecha) strftime(fecha, 11, "%Y-%m-%d", &tm);
  if (hora) strftime(hora, 9, "%H:%M:%S", &tm);
}

time_t parseFechaHora(const char* f, const char* h) {
  int Y, M, D, hh, mm, ss;
  if (sscanf(f, "%d-%d-%d", &Y, &M, &D) != 3 || sscanf(h, "%d:%d:%d", &hh, &mm, &ss) != 3) return 0;
  struct tm tm = {};
  tm.tm_year = Y - 1900; tm.tm_mon = M - 1; tm.tm_mday = D;
  tm.tm_hour = hh; tm.tm_min = mm; tm.tm_sec = ss;
  return mktime(&tm);
}

void iniciarReloj() {
  char mes[4]; int d, y, hh, mm, ss;
  sscanf(__DATE__, "%3s %d %d", mes, &d, &y);
  sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);
  const char* meses = "JanFebMarAprMayJunJulAugSepOctNovDec";
  struct tm tm = {};
  tm.tm_year = y - 1900; tm.tm_mon = (strstr(meses, mes) - meses) / 3; tm.tm_mday = d;
  tm.tm_hour = hh; tm.tm_min = mm; tm.tm_sec = ss;
  baseEpoch = mktime(&tm);
  baseUs = esp_timer_get_time();
}

// ============================================================
// MODULO 6: REGISTRO EN microSD (JSON)
// ============================================================

enum TipoEvento : uint8_t { T_SUMA, T_RESTA, T_GAME, T_SET, T_UNDO, T_SET3_NORMAL, T_SET3_STB };
const char* const TIPO_TXT[] = {"SUMA_PUNTO", "RESTA_PUNTO", "FIN_GAME", "FIN_SET", "UNDO", "SET3_NORMAL", "SET3_SUPER_TIEBREAK"};
const char* const DESC_TXT[] = {
  "Punto sumado al equipo %c", "Correccion de punto del equipo %c",
  "Game ganado por equipo %c", "Set ganado por equipo %c",
  "Ultima accion de puntuacion deshecha", "Tercer set normal (games)",
  "Tercer set: super tie-break a 10"
};

struct Evento {
  char hora[9];
  uint8_t tipo;
  char equipo;
  const char* origen;
  uint8_t p[2], g[2], s[2];
};

const int MAX_EVENTOS = 600;
Evento eventos[MAX_EVENTOS];
int totalEventos = 0;

const char* DIRECTORIO = "/PARTIDOS";
SPIClass spiSD(FSPI);
bool sdOK = false;
int siguienteNumero = 1;
int numeroPartido = 0;
bool registroAbierto = false;   // hay un partido en curso aun no cerrado en la SD
char rutaArchivo[32];
char fechaIni[11], horaIni[9];
int ultimoSet[2] = {0, 0};

void registrarEvento(uint8_t tipo, int eq) {
  if (!registroAbierto || totalEventos >= MAX_EVENTOS) return;
  Evento &e = eventos[totalEventos++];
  formatoFecha(ahoraEpoch(), nullptr, e.hora);
  e.tipo = tipo;
  e.equipo = (eq < 0) ? '-' : (char)('A' + eq);
  e.origen = origenActual;
  for (int i = 0; i < 2; i++) {
    e.p[i] = puntosEq[i]; e.g[i] = gamesEq[i]; e.s[i] = setsEq[i];
  }
  LOG("EVENTO %s %c\n", TIPO_TXT[tipo], e.equipo);
}

// Reescribe el JSON completo del partido actual (se llama en hitos, no en cada punto).
void guardarPartido(const char* estado) {
  if (!sdOK || numeroPartido == 0) return;
  char ff[11], hf[9], desc[64];
  formatoFecha(ahoraEpoch(), ff, hf);

  if (SD.exists(rutaArchivo)) SD.remove(rutaArchivo);
  File f = SD.open(rutaArchivo, FILE_WRITE);
  if (!f) { LOG("ERROR: no se pudo crear %s\n", rutaArchivo); return; }

  f.printf("{\n  \"partido_id\": %d,\n  \"modalidad\": \"%s\",\n  \"estado\": \"%s\",\n", numeroPartido, MODOS_TXT[modoJuego], estado);
  f.printf("  \"fecha\": \"%s\",\n  \"hora\": \"%s\",\n  \"fecha_fin\": \"%s\",\n  \"hora_fin\": \"%s\",\n", fechaIni, horaIni, ff, hf);
  f.printf("  \"resultado\": {\n    \"sets_A\": %d,\n    \"sets_B\": %d,\n    \"games_A_ultimo_set\": %d,\n    \"games_B_ultimo_set\": %d\n  },\n",
           setsEq[0], setsEq[1], ultimoSet[0], ultimoSet[1]);
  f.print("  \"eventos\": [\n");
  for (int i = 0; i < totalEventos; i++) {
    const Evento &e = eventos[i];
    snprintf(desc, sizeof(desc), DESC_TXT[e.tipo], e.equipo);
    f.printf("    {\"id\": %d, \"hora\": \"%s\", \"tipo\": \"%s\", \"equipo\": \"%c\", \"origen\": \"%s\", "
             "\"puntos_A\": %d, \"puntos_B\": %d, \"games_A\": %d, \"games_B\": %d, \"sets_A\": %d, \"sets_B\": %d, "
             "\"descripcion\": \"%s\"}%s\n",
             i + 1, e.hora, TIPO_TXT[e.tipo], e.equipo, e.origen,
             e.p[0], e.p[1], e.g[0], e.g[1], e.s[0], e.s[1], desc, (i < totalEventos - 1) ? "," : "");
  }
  f.print("  ]\n}\n");
  f.close();
  LOG("JSON guardado: %s (%s)\n", rutaArchivo, estado);
}

void iniciarRegistro() {
  numeroPartido = siguienteNumero++;
  snprintf(rutaArchivo, sizeof(rutaArchivo), "%s/partido_%03d.json", DIRECTORIO, numeroPartido);
  formatoFecha(ahoraEpoch(), fechaIni, horaIni);
  totalEventos = 0;
  ultimoSet[0] = ultimoSet[1] = 0;
  registroAbierto = true;
  guardarPartido("EN_CURSO");
}

void iniciarSD() {
  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdOK = SD.begin(SD_CS, spiSD, SD_FREQ);
  if (!sdOK) return;
  if (!SD.exists(DIRECTORIO) && !SD.mkdir(DIRECTORIO)) { sdOK = false; return; }

  // Buscar el ultimo numero de partido existente
  int maxN = 0;
  File dir = SD.open(DIRECTORIO);
  while (File f = dir.openNextFile()) {
    const char* n = f.name();
    const char* b = strrchr(n, '/');
    if (b) n = b + 1;
    int num;
    if (sscanf(n, "partido_%d.json", &num) == 1 && num > maxN) maxN = num;
    f.close();
  }
  dir.close();
  siguienteNumero = maxN + 1;

  // Continuar el reloj desde el ultimo registro guardado
  if (maxN > 0) {
    char ruta[32];
    snprintf(ruta, sizeof(ruta), "%s/partido_%03d.json", DIRECTORIO, maxN);
    File f = SD.open(ruta, FILE_READ);
    if (f) {
      JsonDocument filtro;
      filtro["fecha"] = true; filtro["hora"] = true;
      filtro["fecha_fin"] = true; filtro["hora_fin"] = true;
      JsonDocument doc;
      if (!deserializeJson(doc, f, DeserializationOption::Filter(filtro))) {
        const char* fe = doc["fecha_fin"] | "";
        const char* ho = doc["hora_fin"] | "";
        if (!fe[0]) { fe = doc["fecha"] | ""; ho = doc["hora"] | ""; }
        time_t t = parseFechaHora(fe, ho);
        if (t > baseEpoch) { baseEpoch = t; baseUs = esp_timer_get_time(); }
      }
      f.close();
    }
  }
}

// ============================================================
// MODULO 7: PRIMITIVAS GRAFICAS
// ============================================================

void dibujarMiniNumero(int x, int y, int numero, uint16_t color) {
  if (numero < 0 || numero > 9) return;
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 4; j++)
      if (font4x6[numero][i] & (1 << (3 - j))) pantalla->drawPixel(x + j, y + i, color);
}

void dibujarPantallaModo() {
  pantalla->clearScreen();

  // "MODO" en fuente personalizada de 6x8 px por caracter.
  // Ancho total: 4*6 + 3 espacios = 27 px; queda centrado en 32 px.
  const uint8_t glifos[4][8] = {
    // M
    {0b100001, 0b110011, 0b101101, 0b100001,
     0b100001, 0b100001, 0b100001, 0b100001},
    // O
    {0b011110, 0b100001, 0b100001, 0b100001,
     0b100001, 0b100001, 0b100001, 0b011110},
    // D
    {0b111100, 0b100110, 0b100011, 0b100001,
     0b100001, 0b100011, 0b100110, 0b111100},
    // O
    {0b011110, 0b100001, 0b100001, 0b100001,
     0b100001, 0b100001, 0b100001, 0b011110}
  };

  const int xInicio = 2;
  for (int c = 0; c < 4; c++) {
    int bx = xInicio + c * 7;
    for (int y = 0; y < 8; y++) {
      for (int x = 0; x < 6; x++) {
        if (glifos[c][y] & (1 << (5 - x))) {
          pantalla->drawPixel(bx + x, y, colorCeleste);
        }
      }
    }
  }

  // Se conserva la numeracion interna 0..3; solo se dibuja 1..4.
  const int posiciones[4] = {1, 9, 18, 27};
  const uint16_t colores[4] = {colorRojo, colorAzulOscuro, colorAmarillo, colorVerde};
  for (int i = 0; i < 4; i++) dibujarMiniNumero(posiciones[i], 10, i + 1, colores[i]);
}

void dibujarConfirmacionModo() {
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);

  const char* etiqueta[4] = {"ORO", "VENT", "STAR", "ST-C"};
  const uint16_t colores[4] = {colorRojo, colorAzulOscuro, colorAmarillo, colorVerde};
  const char* txt = etiqueta[modoJuego];
  int ancho = (int)strlen(txt) * 6;
  int x = (32 - ancho) / 2;

  pantalla->setTextColor(colores[modoJuego]);
  pantalla->setCursor(x, 5);
  pantalla->print(txt);
}

void dibujarPantallaSTB() {
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);

  // Textos compactos para que ambos entren en el panel logico de 32x16.
  pantalla->setTextColor(colorAmarillo);
  pantalla->setCursor(1, 0);
  pantalla->print("STB?");

  pantalla->setTextColor(colorBlanco);
  pantalla->setCursor(1, 8);
  pantalla->print("0N 1S");
}

void dibujarIndicadorDesempate() {
  const uint8_t letraT[5] = {0b1111, 0b0110, 0b0110, 0b0110, 0b0110};
  const uint8_t letraS[5] = {0b1111, 0b1000, 0b1111, 0b0001, 0b1111};
  const uint8_t *glyph = superTiebreak ? letraS : letraT;
  uint16_t c = superTiebreak ? colorAmarillo : colorCeleste;
  for (int y = 0; y < 5; y++)
    for (int x = 0; x < 4; x++)
      if (glyph[y] & (1 << (3 - x))) pantalla->drawPixel(15 + x, 5 + y, c);
}

void imprimirPuntoPanel(int eq, int y, uint16_t color) {
  pantalla->setTextColor(color);
  pantalla->setCursor(20, y);
  if (tiebreak || superTiebreak) pantalla->print(puntosEq[eq]);
  else if (puntosEq[eq] == 4 && modoJuego >= 1) pantalla->print("Ad");
  else if (puntosEq[eq] >= 4) pantalla->print("40");
  else pantalla->print(VALORES_PUNTOS[puntosEq[eq]]);
}

void dibujarMarcadorConSigno(int eqSigno, char signo) {
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);

  dibujarMiniNumero(2, 1, setsEq[0], colorAzul);
  dibujarMiniNumero(10, 1, gamesEq[0], colorAzul);
  dibujarMiniNumero(2, 9, setsEq[1], colorVerde);
  dibujarMiniNumero(10, 9, gamesEq[1], colorVerde);

  if (eqSigno == 0 || eqSigno == 1) {
    pantalla->setTextColor(signo == '+' ? colorVerde : colorRojo);
    pantalla->setCursor(23, eqSigno == 0 ? 0 : 8);
    pantalla->print(signo);
  } else {
    // Separador amarillo 2x2 únicamente en la fila del último equipo que anotó.
    if (ultimoEquipoPunto == 0) {  // Equipo A: fila superior
        pantalla->drawPixel(16, 3, colorAmarillo);
        pantalla->drawPixel(17, 3, colorAmarillo);
        pantalla->drawPixel(16, 4, colorAmarillo);
        pantalla->drawPixel(17, 4, colorAmarillo);
    }
    else if (ultimoEquipoPunto == 1) {  // Equipo B: fila inferior
        pantalla->drawPixel(16, 11, colorAmarillo);
        pantalla->drawPixel(17, 11, colorAmarillo);
        pantalla->drawPixel(16, 12, colorAmarillo);
        pantalla->drawPixel(17, 12, colorAmarillo);
    }
    imprimirPuntoPanel(0, 0, colorAzul);
    imprimirPuntoPanel(1, 8, colorVerde);
  }
  if (tiebreak || superTiebreak) dibujarIndicadorDesempate();
  if (bloqueoFisico) pantalla->drawPixel(31, 15, colorRojo);   // punto rojo = modo "solo app"
}

void actualizarPantallaMarcador() {
  if (partidoTerminado) return;
  if (feedbackActivo) dibujarMarcadorConSigno(feedbackEquipo, feedbackSigno);
  else dibujarMarcadorConSigno(-1, 0);
}

void refrescarPantalla() {
  if (introModoActivo) dibujarConfirmacionModo();
  else if (esperandoModo) dibujarPantallaModo();
  else if (preguntandoSuperTB) dibujarPantallaSTB();
  else actualizarPantallaMarcador();
}

void mostrarFeedbackPunto(int eq, char signo) {
  feedbackActivo = true;
  feedbackEquipo = eq;
  feedbackSigno = signo;
  feedbackInicio = millis();
  dibujarMarcadorConSigno(eq, signo);
}

void actualizarIntroModo() {
  if (!introModoActivo) return;
  if (millis() - inicioIntroModo >= DURACION_INTRO_MODO_MS) {
    introModoActivo = false;
    actualizarPantallaMarcador();
  }
}

void actualizarFeedback() {
  if (!feedbackActivo || introModoActivo) return;
  if (millis() - feedbackInicio >= DURACION_FEEDBACK_MS) {
    feedbackActivo = false;
    feedbackEquipo = -1;
    feedbackSigno = 0;
    actualizarPantallaMarcador();
  }
}

void animarGanadorPanel() {
  if (millis() - ultimoScrollGanador < 90) return;
  ultimoScrollGanador = millis();
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);
  pantalla->setTextColor(ganador == 0 ? colorAzul : colorVerde);
  pantalla->setCursor(posicionScrollGanador, 4);
  pantalla->print(ganador == 0 ? "GANADOR A" : "GANADOR B");
  posicionScrollGanador--;
  if (posicionScrollGanador < -54) posicionScrollGanador = 32;
}

// ============================================================
// MODULO 8: PREGUNTAS (MODO / 3ER SET) Y CICLO DEL PARTIDO
// ============================================================

void seleccionarModoJuego() {
  esperandoModo = true;
  preguntandoSuperTB = false;
  feedbackActivo = false;
  undoDisponible = false;
  tPregunta = millis();
  dibujarPantallaModo();
}

void preguntarSuperTieBreak() {
  preguntandoSuperTB = true;
  feedbackActivo = false;
  tPregunta = millis();
  dibujarPantallaSTB();
}

void seleccionarModo(int m) {
  modoJuego = m;
  esperandoModo = false;
  puntosEq[0] = puntosEq[1] = 0;
  gamesEq[0] = gamesEq[1] = 0;
  setsEq[0] = setsEq[1] = 0;
  tiebreak = superTiebreak = false;
  starpoint = 0;
  ganador = -1;
  partidoTerminado = false;
  animarMensajeGanador = false;
  undoDisponible = false;
  feedbackActivo = false;
  introModoActivo = true;
  inicioIntroModo = millis();
  iniciarRegistro();
  dibujarConfirmacionModo();
}

void elegirTercerSet(bool stb) {
  preguntandoSuperTB = false;
  puntosEq[0] = puntosEq[1] = 0;
  gamesEq[0] = gamesEq[1] = 0;
  tiebreak = false;
  starpoint = 0;
  superTiebreak = stb;
  feedbackActivo = false;
  registrarEvento(stb ? T_SET3_STB : T_SET3_NORMAL, -1);
  actualizarPantallaMarcador();
}

void finalizarPartido(int eq) {
  partidoTerminado = true;
  ganador = eq;
  preguntandoSuperTB = false;
  esperandoModo = false;
  feedbackActivo = false;
  animarMensajeGanador = true;
  posicionScrollGanador = 32;
  ultimoScrollGanador = 0;
  guardarPartido("FINALIZADO");
  registroAbierto = false;
}

void resetearPartido() {
  puntosEq[0] = puntosEq[1] = 0;
  gamesEq[0] = gamesEq[1] = 0;
  setsEq[0] = setsEq[1] = 0;
  starpoint = 0;
  tiebreak = superTiebreak = false;
  partidoTerminado = false;
  animarMensajeGanador = false;
  posicionScrollGanador = 32;
  ganador = -1;
  seleccionarModoJuego();
}

// Reiniciar (R): cierra el partido en curso como REINICIADO y vuelve a preguntar MODO.
void accionReset() {
  if (registroAbierto) {
    guardarPartido("REINICIADO");
    registroAbierto = false;
  }
  resetearPartido();
}

// ============================================================
// MODULO 9: LOGICA DE PUNTUACION
// ============================================================

void guardarEstadoAnterior() {
  for (int i = 0; i < 2; i++) {
    estadoAnterior.puntos[i] = puntosEq[i];
    estadoAnterior.games[i] = gamesEq[i];
    estadoAnterior.sets[i] = setsEq[i];
  }
  estadoAnterior.starpoint = starpoint;
  estadoAnterior.tiebreak = tiebreak;
  estadoAnterior.superTiebreak = superTiebreak;
  undoDisponible = true;
}

void deshacerUltimaAccion() {
  if (!undoDisponible || esperandoModo) return;
  for (int i = 0; i < 2; i++) {
    puntosEq[i] = estadoAnterior.puntos[i];
    gamesEq[i] = estadoAnterior.games[i];
    setsEq[i] = estadoAnterior.sets[i];
  }
  starpoint = estadoAnterior.starpoint;
  tiebreak = estadoAnterior.tiebreak;
  superTiebreak = estadoAnterior.superTiebreak;

  // El snapshot siempre se toma con el partido en juego.
  if (partidoTerminado) registroAbierto = true;   // reabre el registro finalizado
  partidoTerminado = false;
  animarMensajeGanador = false;
  preguntandoSuperTB = false;
  ganador = -1;
  feedbackActivo = false;
  undoDisponible = false;

  registrarEvento(T_UNDO, -1);
  guardarPartido("EN_CURSO");
  actualizarPantallaMarcador();
}

void registrarSet(int eq) {
  if (superTiebreak) { ultimoSet[0] = puntosEq[0]; ultimoSet[1] = puntosEq[1]; }
  else {
    ultimoSet[0] = gamesEq[0]; ultimoSet[1] = gamesEq[1];
    if (tiebreak) ultimoSet[eq]++;   // 7-6
  }
  setsEq[eq]++;
  puntosEq[0] = puntosEq[1] = 0;
  gamesEq[0] = gamesEq[1] = 0;
  tiebreak = superTiebreak = false;
  starpoint = 0;
  feedbackActivo = false;
  registrarEvento(T_SET, eq);

  if (setsEq[eq] >= 2) { finalizarPartido(eq); return; }
  if (setsEq[0] == 1 && setsEq[1] == 1) preguntarSuperTieBreak();
}

void registrarGame(int eq) {
  int rival = 1 - eq;
  gamesEq[eq]++;
  puntosEq[0] = puntosEq[1] = 0;
  starpoint = 0;
  registrarEvento(T_GAME, eq);

  if (gamesEq[eq] >= 6 && gamesEq[eq] >= gamesEq[rival] + 2) { registrarSet(eq); return; }
  if (gamesEq[0] == 6 && gamesEq[1] == 6) tiebreak = true;
}

void sumarPunto(int eq) {
  if (partidoTerminado || esperandoModo || preguntandoSuperTB) return;
  guardarEstadoAnterior();

  // Registrar qué equipo anotó el último punto.
  ultimoEquipoPunto = eq;
  int rival = 1 - eq;
  bool anotaGame = false, anotaSet = false;

  if (tiebreak || superTiebreak) {
    puntosEq[eq]++;
    const int meta = superTiebreak ? 10 : 7;
    if (puntosEq[eq] >= meta && puntosEq[eq] >= puntosEq[rival] + 2) anotaSet = true;
  } else if (modoJuego == 0) {
    puntosEq[eq]++;
    if (puntosEq[eq] >= 4) anotaGame = true;
  } else if (modoJuego == 1) {
    if (puntosEq[rival] == 4) puntosEq[0] = puntosEq[1] = 3;
    else if (puntosEq[eq] == 4) anotaGame = true;
    else if (puntosEq[eq] == 3 && puntosEq[rival] == 3) puntosEq[eq] = 4;
    else if (puntosEq[eq] == 3 && puntosEq[rival] < 3) anotaGame = true;
    else puntosEq[eq]++;
  } else {
    const int maxIgualaciones = (modoJuego == 2) ? 2 : 1;
    if (puntosEq[rival] == 4) { puntosEq[0] = puntosEq[1] = 3; starpoint++; }
    else if (puntosEq[eq] == 4) anotaGame = true;
    else if (puntosEq[eq] == 3 && puntosEq[rival] == 3) {
      if (starpoint >= maxIgualaciones) anotaGame = true;
      else puntosEq[eq] = 4;
    }
    else if (puntosEq[eq] == 3 && puntosEq[rival] < 3) anotaGame = true;
    else puntosEq[eq]++;
  }

  registrarEvento(T_SUMA, eq);
  if (anotaSet) registrarSet(eq);
  else if (anotaGame) registrarGame(eq);

  // Checkpoint en SD al cerrar game/set (si el partido termino, ya se guardo FINALIZADO)
  if ((anotaGame || anotaSet) && registroAbierto) guardarPartido("EN_CURSO");

  if (!partidoTerminado && !preguntandoSuperTB) mostrarFeedbackPunto(eq, '+');
}

void restarPunto(int eq) {
  if (partidoTerminado || esperandoModo || preguntandoSuperTB) return;
  if (puntosEq[eq] <= 0) return;
  guardarEstadoAnterior();
  puntosEq[eq]--;
  registrarEvento(T_RESTA, eq);
  mostrarFeedbackPunto(eq, '-');
}

// ============================================================
// MODULO 10: ENTRADAS (RF, SENSORES, PULSADORES, TIMEOUTS)
// ============================================================

// ---- Accion de un boton RF (idx 0..3 = A..D) segun el contexto ----
void accionRF(int idx) {
  if (introModoActivo) return;
  origenActual = "RF_433MHZ";
  if (esperandoModo) seleccionarModo(idx);
  else if (preguntandoSuperTB) { if (idx < 2) elegirTercerSet(idx == 1); }
  else if (partidoTerminado) { if (idx == 0) accionReset(); }
  else if (idx < 2) sumarPunto(idx);
  else restarPunto(idx - 2);
}

// Filtro por estabilidad: evita aceptar rebotes/pulsos espurios del receptor.
bool rfRaw[4] = {false, false, false, false};
bool rfEstable[4] = {false, false, false, false};
unsigned long rfCambio[4] = {0, 0, 0, 0};
bool rfPend[2] = {false, false};      // A y B esperan posible doble click
unsigned long rfT[2] = {0, 0};

void procesarPulsacionRF(int i, unsigned long now) {
  if (introModoActivo) return;

  if (i >= 2) {
    accionRF(i);
  } else if (rfPend[i]) {
    // Segundo flanco estable dentro de la ventana: doble clic.
    rfPend[i] = false;
    origenActual = "RF_433MHZ";
    if (i == 0) deshacerUltimaAccion();
    else accionReset();
  } else {
    rfPend[i] = true;
    rfT[i] = now;
  }
}

void leerRF() {
  unsigned long now = millis();

  for (int i = 0; i < 4; i++) {
    bool lectura = (digitalRead(RF_PINS[i]) == HIGH);

    if (lectura != rfRaw[i]) {
      rfRaw[i] = lectura;
      rfCambio[i] = now;
    }

    // Solo cambia el estado logico si la entrada permanecio estable.
    if ((now - rfCambio[i] >= RF_DEBOUNCE_MS) && (rfRaw[i] != rfEstable[i])) {
      rfEstable[i] = rfRaw[i];

      // Se registra una sola pulsacion al pasar a HIGH.
      if (rfEstable[i]) procesarPulsacionRF(i, now);
    }
  }

  // Confirmacion del clic simple una vez vencida la ventana de doble clic.
  for (int i = 0; i < 2; i++) {
    if (rfPend[i] && now - rfT[i] >= DOBLE_CLICK_MS) {
      rfPend[i] = false;
      accionRF(i);
    }
  }
}

// ---- Sensores: la accion se decide al soltar, segun el tiempo marcado ----
bool sRaw[2] = {false, false}, sEst[2] = {false, false};
unsigned long sT[2] = {0, 0}, sIni[2] = {0, 0};
int sEtapa[2] = {0, 0};

int etapaDuracion(unsigned long d) {
  int e = 0;
  for (int k = 0; k < 4; k++) if (d >= T_SENSOR[k]) e = k + 1;
  return e;
}

void dibujarEtapa(int i, int e) {
  uint16_t col[5] = {0, colorCeleste, colorAzulOscuro, colorBlanco, colorRojo};
  for (int k = 0; k < e && k < 4; k++) {

    if (ultimoEquipoPunto == 1) {
        // Equipo B: fila inferior.
        switch (k) {
            case 0: pantalla->drawPixel(16, 11, col[e]); break;
            case 1: pantalla->drawPixel(17, 11, col[e]); break;
            case 2: pantalla->drawPixel(16, 12, col[e]); break;
            case 3: pantalla->drawPixel(17, 12, col[e]); break;
        }
    }
    else if (ultimoEquipoPunto == 0) {
        // Equipo A: fila superior.
        switch (k) {
            case 0: pantalla->drawPixel(16, 3, col[e]); break;
            case 1: pantalla->drawPixel(17, 3, col[e]); break;
            case 2: pantalla->drawPixel(16, 4, col[e]); break;
            case 3: pantalla->drawPixel(17, 4, col[e]); break;
        }
    }
  }
}

void accionSensor(int i, int e) {   // i: 0=Sensor 1 (equipo A), 1=Sensor 2 (equipo B)
  if (introModoActivo) return;
  origenActual = "INFRARROJO";
  if (e == 4) { accionReset(); return; }
  if (e == 3) { deshacerUltimaAccion(); return; }
  if (e == 0 || esperandoModo) return;
  if (preguntandoSuperTB) { if (e == 1) elegirTercerSet(i == 1); return; }
  if (partidoTerminado) { accionReset(); return; }
  if (e == 1) sumarPunto(i);
  else restarPunto(i);
}

// -1 = sin bloqueo; 0/1 = sensor que tomo el control de la deteccion actual.
int sensorBloqueado = -1;

void leerSensores() {
  unsigned long now = millis();

  // Durante la confirmacion del modo no se aceptan ni acumulan detecciones.
  if (introModoActivo) {
    sensorBloqueado = -1;
    for (int i = 0; i < 2; i++) {
      bool nivel = (digitalRead(SENSOR_PINS[i]) == HIGH);
      sRaw[i] = sEst[i] = nivel;
      sT[i] = now;
      sEtapa[i] = 0;
    }
    return;
  }

  // Primero actualizar el antirrebote de ambos sensores.
  for (int i = 0; i < 2; i++) {
    bool det = (digitalRead(SENSOR_PINS[i]) == HIGH);
    if (det != sRaw[i]) {
      sRaw[i] = det;
      sT[i] = now;
    }

    if (now - sT[i] >= DEBOUNCE_MS) {
      if (det != sEst[i]) {
        sEst[i] = det;

        if (sensorBloqueado == -1) {
          // El primer sensor que alcanza estado estable obtiene el bloqueo.
          if (det) {
            sensorBloqueado = i;
            sIni[i] = sT[i];
            sEtapa[i] = 0;
          }
        } else if (i == sensorBloqueado && !det) {
          // Solo el propietario puede cerrar la deteccion y ejecutar la accion.
          int e = etapaDuracion(sT[i] - sIni[i]);
          if (sEtapa[i] > 0) refrescarPantalla();
          sEtapa[i] = 0;

          int sensorQueTermino = sensorBloqueado;
          sensorBloqueado = -1;
          accionSensor(sensorQueTermino, e);

          // Sincronizar el otro sensor: si quedo tapado durante el bloqueo,
          // no debe generar un punto al liberarse el sensor propietario.
          int otro = 1 - sensorQueTermino;
          bool estadoActualOtro = (digitalRead(SENSOR_PINS[otro]) == HIGH);
          sRaw[otro] = estadoActualOtro;
          sEst[otro] = estadoActualOtro;
          sT[otro] = now;
          sEtapa[otro] = 0;
        }
        // Si el sensor no es propietario, su estado se actualiza en silencio.
      }
    }
  }

  // Solo el sensor propietario puede mostrar progreso de tiempo.
  if (sensorBloqueado >= 0) {
    int i = sensorBloqueado;
    if (sEst[i]) {
      int e = etapaDuracion(now - sIni[i]);
      if (e != sEtapa[i]) {
        sEtapa[i] = e;
        dibujarEtapa(i, e);
      }
    }
  }
}

// ---- Pulsadores fisicos de modalidad ----
bool bPrev[4] = {true, true, true, true};
unsigned long bT[4] = {0, 0, 0, 0};

void leerBotones() {
  if (introModoActivo) return;
  unsigned long now = millis();
  for (int j = 0; j < 4; j++) {
    bool s = digitalRead(BTN_PINS[j]);
    if (!s && bPrev[j] && now - bT[j] >= DEBOUNCE_MS) {
      bT[j] = now;
      if (esperandoModo) { origenActual = "PULSADOR"; seleccionarModo(j); }
    }
    bPrev[j] = s;
  }
}

// ---- 10 s sin respuesta: MODO=Ventaja / 3er set normal ----
void revisarTimeouts() {
  if (!(esperandoModo || preguntandoSuperTB)) return;
  if (millis() - tPregunta < TIMEOUT_PREGUNTA_MS) return;
  origenActual = "AUTO";
  if (esperandoModo) seleccionarModo(1);
  else elegirTercerSet(false);
}

// ============================================================
// MODULO 11: SETUP Y LOOP
// ============================================================

void setup() {
#if DEBUG
  Serial.begin(115200);
#endif
  for (int i = 0; i < 4; i++) { pinMode(RF_PINS[i], INPUT); pinMode(BTN_PINS[i], INPUT_PULLUP); }
  pinMode(SENSOR_PINS[0], INPUT);
  pinMode(SENSOR_PINS[1], INPUT);

  // Tomar el nivel inicial para no interpretar un boton ya pulsado
  // como una nueva pulsacion al arrancar.
  unsigned long inicioEntradas = millis();
  for (int i = 0; i < 4; i++) {
    bool nivel = (digitalRead(RF_PINS[i]) == HIGH);
    rfRaw[i] = rfEstable[i] = nivel;
    rfCambio[i] = inicioEntradas;
  }
  for (int i = 0; i < 2; i++) {
    bool nivel = (digitalRead(SENSOR_PINS[i]) == HIGH);
    sRaw[i] = sEst[i] = nivel;
    sT[i] = inicioEntradas;
  }

  HUB75_I2S_CFG::i2s_pins pins = {
    R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
    A_PIN, B_PIN, C_PIN, D_PIN, E_PIN, LAT_PIN, OE_PIN, CLK_PIN
  };
  HUB75_I2S_CFG config(DMA_RES_X, DMA_RES_Y, DMA_CHAIN, pins);
  config.clkphase = false;

  dma_display = new MatrixPanel_I2S_DMA(config);
  dma_display->begin();
  dma_display->setBrightness8(brilloActual);
  pantalla = new PanelP10_2S(dma_display);

  colorVerde = dma_display->color565(0, 255, 0);
  colorAzul = dma_display->color565(0, 150, 255);
  colorBlanco = dma_display->color565(255, 255, 255);
  colorAmarillo = dma_display->color565(255, 255, 0);
  colorCeleste = dma_display->color565(0, 220, 255);
  colorRojo = dma_display->color565(255, 0, 0);
  colorAzulOscuro = dma_display->color565(0, 60, 255);

  iniciarReloj();
  iniciarSD();
  iniciarApp();

  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);
  pantalla->setTextColor(sdOK ? colorVerde : colorRojo);
  pantalla->setCursor(1, 4);
  pantalla->print(sdOK ? "SD OK" : "NO SD");
  delay(1500);

  seleccionarModoJuego();
}

void loop() {
  servirApp();
  if (bloqueoFisico) resincronizarEntradas();
  else { leerRF(); leerSensores(); leerBotones(); }
  actualizarIntroModo();
  actualizarFeedback();
  revisarTimeouts();
  if (partidoTerminado && animarMensajeGanador) animarGanadorPanel();
  delay(2);
}