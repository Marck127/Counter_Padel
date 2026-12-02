/*
  ======== TEST PANEL LED 32x16 P10 HUB75 - ESP32-S3 =========
  Miércoles 2/12/2026 18:47 - APROBADA (sin observaciones)
*/

#include <Adafruit_GFX.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

// --- PINES DE PANTALLA HUB75 ---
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

    void clearScreen() {
      dma->clearScreen();
    }
};

PanelP10_2S *pantalla = nullptr;
uint16_t cRojo, cVerde, cAzul, cBlanco, cAmarillo, cCeleste;

void setup() {
  Serial.begin(115200);
  delay(500);

  HUB75_I2S_CFG::i2s_pins _pins = {
    R1_PIN, G1_PIN, B1_PIN, R2_PIN, G2_PIN, B2_PIN,
    A_PIN, B_PIN, C_PIN, D_PIN, E_PIN, LAT_PIN, OE_PIN, CLK_PIN
  };

  HUB75_I2S_CFG mxconfig(DMA_RES_X, DMA_RES_Y, DMA_CHAIN, _pins);
  mxconfig.clkphase = false;

  dma_display = new MatrixPanel_I2S_DMA(mxconfig);
  dma_display->begin();
  dma_display->setBrightness8(100);

  pantalla = new PanelP10_2S(dma_display);

  cRojo     = dma_display->color565(255, 0, 0);
  cVerde    = dma_display->color565(0, 255, 0);
  cAzul     = dma_display->color565(0, 150, 255);
  cBlanco   = dma_display->color565(255, 255, 255);
  cAmarillo = dma_display->color565(255, 255, 0);
  cCeleste  = dma_display->color565(0, 220, 255);

  Serial.println("=== TEST PANEL P10 HUB75 (32x16) INICIADO ===");
}

void loop() {
  // 1. Marco exterior blanco (verifica bordes 0..31 y 0..15)
  Serial.println("Paso 1: Marco 32x16");
  pantalla->clearScreen();
  pantalla->drawRect(0, 0, 32, 16, cBlanco);
  delay(1500);

  // 2. Barrido de colores en pantalla completa
  uint16_t colores[] = {cRojo, cVerde, cAzul, cAmarillo, cCeleste};
  const char* nombres[] = {"Rojo", "Verde", "Azul", "Amarillo", "Celeste"};

  for (int i = 0; i < 5; i++) {
    Serial.printf("Paso 2: Color %s\n", nombres[i]);
    pantalla->clearScreen();
    pantalla->fillRect(0, 0, 32, 16, colores[i]);
    delay(1000);
  }

  // 3. Texto de prueba arriba y abajo
  Serial.println("Paso 3: Texto TEST / P10");
  pantalla->clearScreen();
  pantalla->setTextSize(1);
  pantalla->setTextWrap(false);
  pantalla->setTextColor(cAzul);
  pantalla->setCursor(4, 1);
  pantalla->print("TEST");
  pantalla->setTextColor(cVerde);
  pantalla->setCursor(2, 9);
  pantalla->print("P10");
  delay(2000);
}