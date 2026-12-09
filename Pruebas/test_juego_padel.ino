/*
  ============================================================
       MARCADOR DE PADEL - ESP32-S3 N16R8
       CONTROL EXCLUSIVO POR MONITOR SERIAL
  ============================================================
  Lunes 7/12/2026 19:23 (corrección de estilo)
  PANEL:
    HUB75 (panel P10 de 32x16)
    Equipo A: AZUL
    Equipo B: VERDE

  COMANDOS (UN SOLO CARACTER):
    0 = Punto de oro
    1 = Ventaja
    2 = Star Point (2 igualaciones)
    3 = Star Point corto (1 igualacion)

    A = Sumar punto al equipo A
    B = Sumar punto al equipo B
    a = Restar punto al equipo A
    b = Restar punto al equipo B

    + = Aumentar brillo
    - = Disminuir brillo
    U = Deshacer la ultima accion de puntuacion (1 nivel)
    R = Reiniciar partido
    ? = Estadisticas y ayuda

  INDICADORES EN PANEL:
    T = Tie-Break convencional
    S = Super-Tie-Break

  SUPER-TIE-BREAK:
    Se pregunta unicamente al llegar a 1-1 en sets.
    0 = Tercer set normal
    1 = Super-Tie-Break a 10 puntos, diferencia de 2.

  ENTRADAS:
    Control exclusivo por Monitor Serial.
  ============================================================
*/

#include <Adafruit_GFX.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// ============================================================
// MODULO 1: CONFIGURACION DE HARDWARE Y PANEL
// ============================================================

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

MatrixPanel_I2S_DMA *dma_display = nullptr;

// ============================================================
// CLASE DE TRADUCCION DEL PANEL
// ============================================================

int brilloActual = 120;
int pixeles_actuales = 0;
int pixeles_maximos = 0;

class PanelP10_2S : public Adafruit_GFX {
public:

  MatrixPanel_I2S_DMA *dma;

  PanelP10_2S(MatrixPanel_I2S_DMA *matrix)
    : Adafruit_GFX(32, 16), dma(matrix) {}

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {

    if (x < 0 || x >= 32 || y < 0 || y >= 16)
      return;

    if (color != 0)
      pixeles_actuales++;

    int dma_x = (31 - x) * 4 + ((y % 8) / 2);
    int scan_bit = 1 - (y % 2);
    int base_y = (y < 8) ? 8 : 0;

    for (int s = 0; s < 8; s += 2) {
      dma->drawPixel(dma_x, base_y + s + scan_bit, color);
    }
  }

  void clearScreen() {
    dma->clearScreen();
    pixeles_actuales = 0;
  }
};

PanelP10_2S *pantalla = nullptr;

// ============================================================
// MODULO 2: PALETA DE COLORES
// ============================================================

uint16_t colorVerde;
uint16_t colorAzul;
uint16_t colorBlanco;
uint16_t colorAmarillo;
uint16_t colorCeleste;
uint16_t colorRojo;
uint16_t colorAzulOscuro;

// ============================================================
// MODULO 3: ESTADO Y VARIABLES DEL PARTIDO
// ============================================================

const int VALORES_PUNTOS[] = {0, 15, 30, 40};

int puntosEq[2] = {0, 0};
int gamesEq[2]  = {0, 0};
int setsEq[2]   = {0, 0};

int modoJuego = 0;
int starpoint = 0;

bool tiebreak = false;
bool superTiebreak = false;

bool partidoTerminado = false;
bool esperandoModo = true;
bool preguntandoSuperTB = false;
bool animarMensajeGanador = false;
int posicionScrollGanador = 32;
unsigned long ultimoScrollGanador = 0;

int ganador = -1;


// ============================================================
// HISTORIAL TEMPORAL EN RAM (PRUEBA, NO ES REGISTRO PERMANENTE)
// En la version final, estos eventos/estados se persistiran en microSD
// como JSON. Por ahora solo se conserva una accion para permitir U.
// ============================================================
struct SnapshotPartido {
  int puntos[2];
  int games[2];
  int sets[2];
  int modoJuego;
  int starpoint;
  bool tiebreak;
  bool superTiebreak;
  bool partidoTerminado;
  bool esperandoModo;
  bool preguntandoSuperTB;
  bool animarMensajeGanador;
  int ganador;
  int posicionScrollGanador;
};

SnapshotPartido estadoAnterior;
bool undoDisponible = false;

// Feedback no bloqueante: el marcador sigue leyendo Serial durante 3 s.
bool feedbackActivo = false;
int feedbackEquipo = -1;
char feedbackSigno = 0;
unsigned long feedbackInicio = 0;
int ultimoEquipoPunto = 0; // Último equipo que anotó: 0 = A, 1 = B.
const unsigned long DURACION_FEEDBACK_MS = 1000;

// ============================================================
// MODULO 4: FUENTE PERSONALIZADA 4x6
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
// MODULO 5: PROTOTIPOS DE FUNCIONES
// ============================================================

// Ciclo principal
void setup();
void loop();

// Interfaz y comunicacion
void seleccionarModoJuego();
void preguntarSuperTieBreak();
void leerComandosSerial();

void imprimirMarcador();
void dibujarMarcadorConSigno(int eqSigno, char signo);
void mostrarFeedbackPunto(int eq, char signo);
void animarGanadorPanel();
void imprimirEstadisticas();
void mostrarAyuda();

void dibujarMiniNumero(int x, int y, int numero, uint16_t color);

void sumarPunto(int eq);
void restarPunto(int eq);
void registrarGame(int eq);
void registrarSet(int eq);

void finalizarPartido(int eq);
void resetearPartido();
void guardarEstadoAnterior();
void deshacerUltimaAccion();
void actualizarFeedback();
void actualizarPantallaMarcador();
void dibujarIndicadorDesempate();
void imprimirEstadoDesempate();


// ============================================================
// MODULO 6: INICIALIZACION
// ============================================================

void setup() {

  Serial.begin(115200);
  Serial.setTimeout(10);

  HUB75_I2S_CFG::i2s_pins pins = {
    R1_PIN, G1_PIN, B1_PIN,
    R2_PIN, G2_PIN, B2_PIN,
    A_PIN, B_PIN, C_PIN, D_PIN, E_PIN,
    LAT_PIN, OE_PIN, CLK_PIN
  };

  HUB75_I2S_CFG config(
    DMA_RES_X,
    DMA_RES_Y,
    DMA_CHAIN,
    pins
  );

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

  pantalla->clearScreen();
  pantalla->drawRect(0, 0, 32, 16, colorBlanco);

  delay(1500);

  seleccionarModoJuego();
}

// ============================================================
// MODULO 7: BUCLE PRINCIPAL
// ============================================================

void loop() {
  // El bucle nunca se bloquea por el feedback visual.
  leerComandosSerial();
  actualizarFeedback();

  if (partidoTerminado && animarMensajeGanador) {
    animarGanadorPanel();
  }
}

// ============================================================
// MODULO 8: INTERFAZ DE SELECCION DE MODALIDAD
// ============================================================

void seleccionarModoJuego() {

  esperandoModo = true;
  preguntandoSuperTB = false;
  feedbackActivo = false;
  undoDisponible = false;

  pantalla->clearScreen();

  const uint8_t glifosModo[5][5] = {
    {0b1001,0b1111,0b1111,0b1001,0b1001},
    {0b0110,0b1001,0b1001,0b1001,0b0110},
    {0b1110,0b1001,0b1001,0b1001,0b1110},
    {0b0110,0b1001,0b1001,0b1001,0b0110},
    {0b0110,0b1001,0b0010,0b0000,0b0010}
  };

  for (int c = 0; c < 5; c++) {

    int bx = 4 + c * 5;

    for (int i = 0; i < 5; i++) {
      for (int j = 0; j < 4; j++) {

        if (glifosModo[c][i] & (1 << (3 - j))) {
          pantalla->drawPixel(bx + j, 1 + i, colorCeleste);
        }

      }
    }
  }

  const int posiciones[4] = {1, 9, 18, 27};

  const uint16_t colores[4] = {
    colorRojo,
    colorAzulOscuro,
    colorAmarillo,
    colorVerde
  };

  for (int i = 0; i < 4; i++) {
    dibujarMiniNumero(posiciones[i], 9, i, colores[i]);
  }

  Serial.println();
  Serial.println(F("================================"));
  Serial.println(F("       MARCADOR DE PADEL"));
  Serial.println(F("================================"));
  Serial.println(F("Seleccione modalidad:"));
  Serial.println(F("0 = Punto de oro"));
  Serial.println(F("1 = Ventaja"));
  Serial.println(F("2 = Star Point"));
  Serial.println(F("3 = Star Point corto"));
  Serial.println(F("--------------------------------"));
  Serial.println(F("Ingrese un solo caracter: 0-3"));
}

// ============================================================
// MODULO 9: INTERFAZ DE SUPER TIE-BREAK
// ============================================================

void preguntarSuperTieBreak() {
  preguntandoSuperTB = true;
  feedbackActivo = false;
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);

  pantalla->setTextColor(colorAmarillo);
  pantalla->setCursor(1, 0);
  pantalla->print("3ER SET");
  pantalla->setTextColor(colorBlanco);
  pantalla->setCursor(1, 8);
  pantalla->print("0=N 1=S");

  Serial.println();
  Serial.println(F("========================================"));
  Serial.println(F("              TERCER SET"));
  Serial.println(F("========================================"));
  Serial.println(F("Los equipos estan 1-1 en sets."));
  Serial.println(F("0 = TERCER SET NORMAL (games)"));
  Serial.println(F("1 = SUPER-TIE-BREAK (a 10 puntos)"));
  Serial.println(F("Ambas modalidades requieren diferencia de 2"));
  Serial.println(F("Ingrese 0 o 1. R = reiniciar partido."));
}

// ============================================================
// MODULO 10: COMUNICACION SERIAL Y COMANDOS
// ============================================================

void leerComandosSerial() {
  while (Serial.available() > 0) {
    char cmd = (char)Serial.read();
    if (cmd == '\n' || cmd == '\r' || cmd == ' ' || cmd == '\t') continue;

    // Comandos globales: siempre disponibles, incluso durante preguntas.
    if (cmd == 'R' || cmd == 'r') {
      resetearPartido();
      continue;
    }
    if (cmd == 'U' || cmd == 'u') {
      deshacerUltimaAccion();
      continue;
    }
    if (cmd == '?') {
      mostrarAyuda();
      imprimirEstadisticas();
      continue;
    }

    // Seleccion de modalidad.
    if (esperandoModo) {
      if (cmd >= '0' && cmd <= '3') {
        modoJuego = cmd - '0';
        esperandoModo = false;
        puntosEq[0] = puntosEq[1] = 0;
        gamesEq[0] = gamesEq[1] = 0;
        setsEq[0] = setsEq[1] = 0;
        tiebreak = false;
        superTiebreak = false;
        starpoint = 0;
        ganador = -1;
        partidoTerminado = false;
        animarMensajeGanador = false;
        undoDisponible = false;
        feedbackActivo = false;
        Serial.println();
        Serial.println(F("MODALIDAD SELECCIONADA."));
        Serial.println(F("PARTIDO INICIADO."));
        mostrarAyuda();
        imprimirMarcador();
      } else {
        Serial.println(F("Seleccione modalidad 0, 1, 2 o 3. R=reiniciar."));
      }
      continue;
    }

    // Eleccion del formato del tercer set.
    if (preguntandoSuperTB) {
      if (cmd == '0' || cmd == '1') {
        preguntandoSuperTB = false;
        puntosEq[0] = puntosEq[1] = 0;
        gamesEq[0] = gamesEq[1] = 0;
        tiebreak = false;
        starpoint = 0;
        superTiebreak = (cmd == '1');
        feedbackActivo = false;

        if (superTiebreak) {
          Serial.println(F("[STB] SUPER-TIE-BREAK ACTIVADO: primero a 10, diferencia de 2."));
        } else {
          Serial.println(F("[SET 3] TERCER SET NORMAL ACTIVADO: games, Tie-Break en 6-6."));
        }
        imprimirEstadoDesempate();
        imprimirMarcador();
      } else {
        Serial.println(F("Respuesta invalida. Envie 0 o 1. R=reiniciar."));
      }
      continue;
    }

    if (partidoTerminado) {
      if (cmd == '+' || cmd == '-') {
        brilloActual = (cmd == '+') ? min(255, brilloActual + 15) : max(0, brilloActual - 15);
        dma_display->setBrightness8(brilloActual);
        imprimirEstadisticas();
      } else {
        Serial.println(F("Partido finalizado. Use U para deshacer la ultima jugada o R para reiniciar."));
      }
      continue;
    }

    switch (cmd) {
      case 'A': sumarPunto(0); break;
      case 'B': sumarPunto(1); break;
      case 'a': restarPunto(0); break;
      case 'b': restarPunto(1); break;
      case '+':
        brilloActual = min(255, brilloActual + 15);
        dma_display->setBrightness8(brilloActual);
        imprimirEstadisticas();
        break;
      case '-':
        brilloActual = max(0, brilloActual - 15);
        dma_display->setBrightness8(brilloActual);
        imprimirEstadisticas();
        break;
      default:
        Serial.println(F("Comando no reconocido. Use ? para ayuda."));
        break;
    }
  }
}

// ============================================================
// MODULO 11: AYUDA Y DOCUMENTACION SERIAL
// ============================================================

void mostrarAyuda() {
  Serial.println();
  Serial.println(F("========== COMANDOS =========="));
  Serial.println(F("0 = Punto de oro | 1 = Ventaja"));
  Serial.println(F("2 = Star Point | 3 = Star Point corto"));
  Serial.println(F("A/B = Sumar punto a equipo A/B"));
  Serial.println(F("a/b = Restar punto actual a equipo A/B"));
  Serial.println(F("U = Deshacer ultima accion (un nivel, RAM)"));
  Serial.println(F("+/- = Aumentar/disminuir brillo"));
  Serial.println(F("R = Reiniciar partido | ? = Ayuda/estadisticas"));
  Serial.println(F("Panel: T = Tie-Break | S = Super-Tie-Break"));
  Serial.println(F("=============================="));
}

// ============================================================
// MODULO 12: PRIMITIVAS GRAFICAS
// ============================================================

void dibujarMiniNumero(int x, int y, int numero, uint16_t color) {

  if (numero < 0 || numero > 9)
    return;

  for (int i = 0; i < 6; i++) {

    for (int j = 0; j < 4; j++) {

      if (font4x6[numero][i] & (1 << (3 - j))) {
        pantalla->drawPixel(x + j, y + i, color);
      }

    }
  }
}

// ============================================================
// MODULO 13: RENDERIZADO DEL MARCADOR Y MENSAJES
// ============================================================

void dibujarIndicadorDesempate() {
  // El hueco central entre Games y puntos identifica el tipo de desempate.
  // T (cyan) = Tie-Break convencional; S (amarillo) = Super-Tie-Break.
  const uint8_t letraT[5] = {0b1111, 0b0110, 0b0110, 0b0110, 0b0110};
  const uint8_t letraS[5] = {0b1111, 0b1000, 0b1111, 0b0001, 0b1111};
  const uint8_t *glyph = superTiebreak ? letraS : letraT;
  uint16_t c = superTiebreak ? colorAmarillo : colorCeleste;
  for (int y = 0; y < 5; y++) {
    for (int x = 0; x < 4; x++) {
      if (glyph[y] & (1 << (3 - x))) pantalla->drawPixel(15 + x, 5 + y, c);
    }
  }
}

void dibujarMarcadorConSigno(int eqSigno, char signo) {
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);

  // Sets y Games siempre permanecen visibles.
  dibujarMiniNumero(2, 1, setsEq[0], colorAzul);
  dibujarMiniNumero(10, 1, gamesEq[0], colorAzul);
  dibujarMiniNumero(2, 9, setsEq[1], colorVerde);
  dibujarMiniNumero(10, 9, gamesEq[1], colorVerde);

  if (eqSigno == 0 || eqSigno == 1) {
    // El signo ocupa el area completa de puntos durante el feedback.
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

    pantalla->setTextColor(colorAzul);
    pantalla->setCursor(20, 0);
    if (tiebreak || superTiebreak) pantalla->print(puntosEq[0]);
    else if (puntosEq[0] == 4 && modoJuego >= 1) pantalla->print("Ad");
    else if (puntosEq[0] >= 4) pantalla->print("40");
    else pantalla->print(VALORES_PUNTOS[puntosEq[0]]);

    pantalla->setTextColor(colorVerde);
    pantalla->setCursor(20, 8);
    if (tiebreak || superTiebreak) pantalla->print(puntosEq[1]);
    else if (puntosEq[1] == 4 && modoJuego >= 1) pantalla->print("Ad");
    else if (puntosEq[1] >= 4) pantalla->print("40");
    else pantalla->print(VALORES_PUNTOS[puntosEq[1]]);

  }

  if (tiebreak || superTiebreak) dibujarIndicadorDesempate();

  if (pixeles_actuales > pixeles_maximos) pixeles_maximos = pixeles_actuales;
}

void mostrarFeedbackPunto(int eq, char signo) {
  feedbackActivo = true;
  feedbackEquipo = eq;
  feedbackSigno = signo;
  feedbackInicio = millis();
  dibujarMarcadorConSigno(eq, signo);
}

void actualizarFeedback() {
  if (!feedbackActivo) return;
  if (millis() - feedbackInicio >= DURACION_FEEDBACK_MS) {
    feedbackActivo = false;
    feedbackEquipo = -1;
    feedbackSigno = 0;
    actualizarPantallaMarcador();
  }
}

void actualizarPantallaMarcador() {
  if (partidoTerminado) return;
  if (feedbackActivo) dibujarMarcadorConSigno(feedbackEquipo, feedbackSigno);
  else dibujarMarcadorConSigno(-1, 0);
}

void imprimirMarcador() {
  actualizarPantallaMarcador();
  imprimirEstadisticas();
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
// MODULO 14: ESTADISTICAS POR SERIAL
// ============================================================

void imprimirEstadoDesempate() {
  if (preguntandoSuperTB) {
    Serial.println(F("ESTADO: ESPERANDO ELECCION DEL TERCER SET (0 normal / 1 STB)."));
  } else if (superTiebreak) {
    Serial.println(F("ESTADO: SUPER-TIE-BREAK (STB) - primero a 10, diferencia de 2."));
  } else if (tiebreak) {
    Serial.println(F("ESTADO: TIE-BREAK (TB) - primero a 7, diferencia de 2."));
  } else if (setsEq[0] == 1 && setsEq[1] == 1) {
    Serial.println(F("ESTADO: TERCER SET NORMAL - games; Tie-Break si llegan a 6-6."));
  } else {
    Serial.println(F("ESTADO: JUEGO NORMAL."));
  }
}

void imprimirEstadisticas() {
  Serial.println();
  Serial.println(F("------------------------------------"));
  Serial.printf("Equipo A: Sets %d | Games %d | Puntos ", setsEq[0], gamesEq[0]);
  if (tiebreak || superTiebreak) Serial.println(puntosEq[0]);
  else if (puntosEq[0] == 4 && modoJuego >= 1) Serial.println(F("Ad"));
  else if (puntosEq[0] >= 4) Serial.println(40);
  else Serial.println(VALORES_PUNTOS[puntosEq[0]]);

  Serial.printf("Equipo B: Sets %d | Games %d | Puntos ", setsEq[1], gamesEq[1]);
  if (tiebreak || superTiebreak) Serial.println(puntosEq[1]);
  else if (puntosEq[1] == 4 && modoJuego >= 1) Serial.println(F("Ad"));
  else if (puntosEq[1] >= 4) Serial.println(40);
  else Serial.println(VALORES_PUNTOS[puntosEq[1]]);

  Serial.printf("Modalidad: %d\n", modoJuego);
  imprimirEstadoDesempate();
  Serial.printf("Brillo: %d/255\n", brilloActual);
  Serial.printf("Pixeles activos (llamadas de dibujo, aprox.): %d\n", pixeles_actuales);
  Serial.printf("Maximo historico (aprox.): %d\n", pixeles_maximos);
  Serial.printf("UNDO disponible: %s\n", undoDisponible ? "SI (U)" : "NO");

  if (partidoTerminado) {
    Serial.println(F("------------------------------------"));
    Serial.printf("*** GANADOR %s ***\n", ganador == 0 ? "A" : "B");
    Serial.println(F("PARTIDO FINALIZADO."));
    Serial.println(F("Use U para deshacer la ultima jugada o R para reiniciar."));
  }
  Serial.println(F("------------------------------------"));
}

// ============================================================
// MODULO 15: LOGICA DE PUNTUACION
// ============================================================

void sumarPunto(int eq) {
  if (partidoTerminado || esperandoModo || preguntandoSuperTB) return;
  guardarEstadoAnterior();

  // Registrar qué equipo anotó el último punto.
  ultimoEquipoPunto = eq;
  int rival = 1 - eq;
  bool anotaGame = false;
  bool anotaSet = false;

  if (tiebreak || superTiebreak) {
    puntosEq[eq]++;
    const int meta = superTiebreak ? 10 : 7;
    if (puntosEq[eq] >= meta && puntosEq[eq] >= puntosEq[rival] + 2) anotaSet = true;
  } else if (modoJuego == 0) {
    // Punto de oro: desde 40-40, el siguiente punto gana el game.
    puntosEq[eq]++;
    if (puntosEq[eq] >= 4) anotaGame = true;
  } else if (modoJuego == 1) {
    // Ventaja tradicional.
    if (puntosEq[rival] == 4) {
      puntosEq[0] = puntosEq[1] = 3;
    } else if (puntosEq[eq] == 4) {
      anotaGame = true;
    } else if (puntosEq[eq] == 3 && puntosEq[rival] == 3) {
      puntosEq[eq] = 4;
    } else if (puntosEq[eq] == 3 && puntosEq[rival] < 3) {
      anotaGame = true;
    } else {
      puntosEq[eq]++;
    }
  } else {
    // Star Point: max. igualaciones configuradas antes del punto decisivo.
    const int maxIgualaciones = (modoJuego == 2) ? 2 : 1;
    if (puntosEq[rival] == 4) {
      puntosEq[0] = puntosEq[1] = 3;
      starpoint++;
    } else if (puntosEq[eq] == 4) {
      anotaGame = true;
    } else if (puntosEq[eq] == 3 && puntosEq[rival] == 3) {
      if (starpoint >= maxIgualaciones) anotaGame = true;
      else puntosEq[eq] = 4;
    } else if (puntosEq[eq] == 3 && puntosEq[rival] < 3) {
      anotaGame = true;
    } else {
      puntosEq[eq]++;
    }
  }

  // Estado real actualizado inmediatamente; el feedback visual no bloquea Serial.
  if (anotaSet) {
    registrarSet(eq);
    if (!preguntandoSuperTB && !partidoTerminado) mostrarFeedbackPunto(eq, '+');
  } else if (anotaGame) {
    registrarGame(eq);
    if (!partidoTerminado && !preguntandoSuperTB) mostrarFeedbackPunto(eq, '+');
  } else {
    mostrarFeedbackPunto(eq, '+');
    imprimirEstadisticas();
  }
}

// ============================================================
// MODULO 16: GESTION DE GAMES
// ============================================================

void registrarGame(int eq) {
  int rival = 1 - eq;
  gamesEq[eq]++;
  puntosEq[0] = puntosEq[1] = 0;
  starpoint = 0;

  Serial.printf("GAME PARA EQUIPO %s. Games: %d-%d\n", eq == 0 ? "A" : "B", gamesEq[0], gamesEq[1]);

  // Set ganado por diferencia de dos games, desde al menos 6.
  if (gamesEq[eq] >= 6 && gamesEq[eq] >= gamesEq[rival] + 2) {
    registrarSet(eq);
    return;
  }

  // En el set normal, 6-6 activa Tie-Break convencional.
  if (gamesEq[0] == 6 && gamesEq[1] == 6) {
    tiebreak = true;
    puntosEq[0] = puntosEq[1] = 0;
    Serial.println(F("[TB] TIE-BREAK ACTIVADO: primero a 7 puntos, diferencia de 2."));
  }

  imprimirMarcador();
}

// ============================================================
// MODULO 17: GESTION DE SETS
// ============================================================

void registrarSet(int eq) {
  setsEq[eq]++;
  puntosEq[0] = puntosEq[1] = 0;
  gamesEq[0] = gamesEq[1] = 0;
  tiebreak = false;
  superTiebreak = false;
  starpoint = 0;
  feedbackActivo = false;

  Serial.println();
  Serial.printf("SET GANADO POR EQUIPO %s. Sets: %d-%d\n", eq == 0 ? "A" : "B", setsEq[0], setsEq[1]);

  if (setsEq[eq] >= 2) {
    finalizarPartido(eq);
    return;
  }

  if (setsEq[0] == 1 && setsEq[1] == 1) {
    preguntarSuperTieBreak();
    return;
  }

  imprimirMarcador();
}

// ============================================================
// MODULO 18: CORRECCION MANUAL DE PUNTOS
// ============================================================

void restarPunto(int eq) {
  if (partidoTerminado || esperandoModo || preguntandoSuperTB) return;
  if (puntosEq[eq] <= 0) {
    Serial.println(F("Ese equipo no tiene puntos actuales para restar. Si la ultima jugada gano un game/set, use U."));
    return;
  }

  guardarEstadoAnterior();
  puntosEq[eq]--;
  // La resta manual solo modifica el punto visible. Para revertir una
  // igualacion Star Point o una jugada que cruzo un game/set, usar U.
  mostrarFeedbackPunto(eq, '-');
  imprimirEstadisticas();
}

// ============================================================
// MODULO 19: CIERRE Y REINICIO DEL PARTIDO
// ============================================================

void finalizarPartido(int eq) {
  partidoTerminado = true;
  ganador = eq;
  preguntandoSuperTB = false;
  esperandoModo = false;
  feedbackActivo = false;
  animarMensajeGanador = true;
  posicionScrollGanador = 32;
  ultimoScrollGanador = 0;

  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);
  pantalla->setTextColor(eq == 0 ? colorAzul : colorVerde);
  pantalla->setCursor(0, 4);
  pantalla->print(eq == 0 ? "GANADOR A" : "GANADOR B");

  Serial.println();
  Serial.println(F("===================================="));
  Serial.println(F("          PARTIDO TERMINADO"));
  Serial.printf("             GANADOR %s\n", eq == 0 ? "A" : "B");
  Serial.println(F("===================================="));
  imprimirEstadisticas();
}

// ============================================================
// REINICIAR PARTIDO
// ============================================================

void resetearPartido() {
  puntosEq[0] = puntosEq[1] = 0;
  gamesEq[0] = gamesEq[1] = 0;
  setsEq[0] = setsEq[1] = 0;
  starpoint = 0;
  tiebreak = false;
  superTiebreak = false;
  partidoTerminado = false;
  preguntandoSuperTB = false;
  animarMensajeGanador = false;
  esperandoModo = true;
  posicionScrollGanador = 32;
  ganador = -1;
  pixeles_maximos = 0;
  feedbackActivo = false;
  undoDisponible = false;

  Serial.println();
  Serial.println(F("===================================="));
  Serial.println(F("             NUEVO PARTIDO"));
  Serial.println(F("===================================="));
  seleccionarModoJuego();
}



// ============================================================
// MODULO 20: HISTORIAL VOLATIL Y DESHACER
// ============================================================

void guardarEstadoAnterior() {
  for (int i = 0; i < 2; i++) {
    estadoAnterior.puntos[i] = puntosEq[i];
    estadoAnterior.games[i] = gamesEq[i];
    estadoAnterior.sets[i] = setsEq[i];
  }
  estadoAnterior.modoJuego = modoJuego;
  estadoAnterior.starpoint = starpoint;
  estadoAnterior.tiebreak = tiebreak;
  estadoAnterior.superTiebreak = superTiebreak;
  estadoAnterior.partidoTerminado = partidoTerminado;
  estadoAnterior.esperandoModo = esperandoModo;
  estadoAnterior.preguntandoSuperTB = preguntandoSuperTB;
  estadoAnterior.animarMensajeGanador = animarMensajeGanador;
  estadoAnterior.ganador = ganador;
  estadoAnterior.posicionScrollGanador = posicionScrollGanador;
  undoDisponible = true;
}

void deshacerUltimaAccion() {
  if (!undoDisponible) {
    Serial.println(F("No hay ninguna jugada para deshacer."));
    return;
  }

  for (int i = 0; i < 2; i++) {
    puntosEq[i] = estadoAnterior.puntos[i];
    gamesEq[i] = estadoAnterior.games[i];
    setsEq[i] = estadoAnterior.sets[i];
  }
  modoJuego = estadoAnterior.modoJuego;
  starpoint = estadoAnterior.starpoint;
  tiebreak = estadoAnterior.tiebreak;
  superTiebreak = estadoAnterior.superTiebreak;
  partidoTerminado = estadoAnterior.partidoTerminado;
  esperandoModo = estadoAnterior.esperandoModo;
  preguntandoSuperTB = estadoAnterior.preguntandoSuperTB;
  animarMensajeGanador = estadoAnterior.animarMensajeGanador;
  ganador = estadoAnterior.ganador;
  posicionScrollGanador = estadoAnterior.posicionScrollGanador;

  feedbackActivo = false;
  undoDisponible = false; // Un nivel de deshacer por seguridad.
  Serial.println(F("[UNDO] Ultima accion de puntuacion revertida."));

  if (partidoTerminado) {
    finalizarPartido(ganador);
  } else if (preguntandoSuperTB) {
    preguntarSuperTieBreak();
  } else if (esperandoModo) {
    seleccionarModoJuego();
  } else {
    imprimirMarcador();
  }
}
