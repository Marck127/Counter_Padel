/*
  ============================================================
   APP: red local (AP) + configuracion WiFi + nube EMQX (MQTT/TLS)
   - AP "Padel-XXXX": configuracion del WiFi del club y modo local (192.168.4.1)
   - STA: se conecta solo al WiFi guardado y publica en EMQX
   Librerias extra: PubSubClient (Nick O'Leary)
  ============================================================
*/
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <mbedtls/sha256.h>
#include "app_html.h"
#include "app_img.h"
#include "config_nube.h"

#define AP_PASS "smarthings"   // clave de la red de configuracion (cambiala por equipo si quieres)

char apSSID[16], token[17];
char tEstado[48], tOnline[48], tCmd[48], tHist[48], tMatch[48], clientId[32];
String wifiSsid, wifiPass;
Preferences prefs;
WebServer server(80);
DNSServer dnsServer;
WiFiClientSecure netTls;
PubSubClient mqtt(netTls);
unsigned long tMqtt = 0, tPub = 0, tChk = 0;
char ultEstado[360] = "";

void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); server.sendHeader("Cache-Control", "no-store"); }

// ---------- estado ----------
void puntoTxt(int eq, char* b) {
  if (tiebreak || superTiebreak) sprintf(b, "%d", puntosEq[eq]);
  else if (puntosEq[eq] == 4 && modoJuego >= 1) strcpy(b, "Ad");
  else if (puntosEq[eq] >= 4) strcpy(b, "40");
  else sprintf(b, "%d", VALORES_PUNTOS[puntosEq[eq]]);
}

void construirEstado(char* buf, size_t n) {
  const char* fase = introModoActivo ? "intro" : esperandoModo ? "modo" : preguntandoSuperTB ? "set3" : partidoTerminado ? "fin" : "juego";
  unsigned long el = millis() - tPregunta;
  int resta = (esperandoModo || preguntandoSuperTB) ? (el >= TIMEOUT_PREGUNTA_MS ? 0 : (int)((TIMEOUT_PREGUNTA_MS - el + 999) / 1000)) : 0;
  char a[8], b[8];
  puntoTxt(0, a); puntoTxt(1, b);
  snprintf(buf, n,
    "{\"fase\":\"%s\",\"modo\":%d,\"pts\":[\"%s\",\"%s\"],\"games\":[%d,%d],\"sets\":[%d,%d],\"tb\":%d,\"gan\":%d,"
    "\"lock\":%d,\"sd\":%d,\"n\":%d,\"undo\":%d,\"resta\":%d,\"ult\":%d}",
    fase, modoJuego, a, b, gamesEq[0], gamesEq[1], setsEq[0], setsEq[1],
    superTiebreak ? 2 : (tiebreak ? 1 : 0), ganador, bloqueoFisico, sdOK, numeroPartido, undoDisponible, resta, ultimoEquipoPunto);
}

void enviarEstado() {
  char buf[360];
  construirEstado(buf, sizeof(buf));
  cors();
  server.send(200, "application/json", buf);
}

// ---------- SD ----------
int listarIds(int* a, int mx) {
  int n = 0;
  if (!sdOK) return 0;
  File dir = SD.open(DIRECTORIO);
  while (File f = dir.openNextFile()) {
    const char* nm = f.name();
    const char* b = strrchr(nm, '/');
    if (b) nm = b + 1;
    int num;
    if (sscanf(nm, "partido_%d.json", &num) == 1 && n < mx) a[n++] = num;
    f.close();
  }
  dir.close();
  for (int i = 1; i < n; i++) { int v = a[i], j = i - 1; while (j >= 0 && a[j] < v) { a[j + 1] = a[j]; j--; } a[j + 1] = v; }   // descendente
  return n;
}

bool leerCabecera(int id, char* buf, size_t n) {   // JSON del partido sin eventos
  char ruta[40];
  snprintf(ruta, sizeof(ruta), "%s/partido_%03d.json", DIRECTORIO, id);
  File f = sdOK ? SD.open(ruta, FILE_READ) : File();
  if (!f) return false;
  size_t r = f.readBytes(buf, n - 2);
  f.close();
  buf[r] = 0;
  char* p = strstr(buf, "\"eventos\"");
  if (!p) return false;
  *p = 0;
  int l = strlen(buf);
  while (l > 0 && (buf[l - 1] == ' ' || buf[l - 1] == '\n' || buf[l - 1] == ',')) buf[--l] = 0;
  buf[l++] = '}'; buf[l] = 0;
  return true;
}

// ---------- comandos (HTTP local y MQTT) ----------
void publicarHist();
void publicarPartido(int id);

void ejecutarComando(const String& c) {
  if (c == "lock1" || c == "lock0") { bloqueoFisico = (c == "lock1"); refrescarPantalla(); return; }
  if (c.startsWith("hora:")) {
    long long t = atoll(c.c_str() + 5);
    if (t > 1700000000LL) { baseEpoch = (time_t)t; baseUs = esp_timer_get_time(); }
    return;
  }
  if (c == "hist") { publicarHist(); return; }
  if (c.startsWith("get:")) { publicarPartido(c.substring(4).toInt()); return; }
  if (introModoActivo) return;
  if (c == "reset") accionReset();
  else if (c == "undo") deshacerUltimaAccion();
  else if (c == "nuevo") { if (partidoTerminado) accionReset(); }
  else if (c.startsWith("modo")) { if (esperandoModo) seleccionarModo(constrain((int)c.substring(4).toInt(), 0, 3)); }
  else if (c == "set3n") { if (preguntandoSuperTB) elegirTercerSet(false); }
  else if (c == "set3s") { if (preguntandoSuperTB) elegirTercerSet(true); }
  else if (c == "sumA") sumarPunto(0);
  else if (c == "sumB") sumarPunto(1);
  else if (c == "restA") restarPunto(0);
  else if (c == "restB") restarPunto(1);
}

void atenderCmd() { origenActual = "APP"; ejecutarComando(server.arg("c")); enviarEstado(); }

void atenderHora() {
  ejecutarComando("hora:" + server.arg("t"));
  cors();
  server.send(200, "text/plain", "ok");
}

void atenderLista() {
  int a[200], n = listarIds(a, 200);
  String s = "[";
  for (int i = 0; i < n; i++) { if (i) s += ','; s += a[i]; }
  s += "]";
  cors();
  server.send(200, "application/json", s);
}

void atenderResumen() {
  char buf[640];
  if (!leerCabecera(server.arg("id").toInt(), buf, sizeof(buf))) { server.send(404, "text/plain", "no existe"); return; }
  cors();
  server.send(200, "application/json", buf);
}

void atenderPartido() {
  char ruta[40];
  snprintf(ruta, sizeof(ruta), "%s/partido_%03d.json", DIRECTORIO, (int)server.arg("id").toInt());
  File f = sdOK ? SD.open(ruta, FILE_READ) : File();
  if (!f) { server.send(404, "text/plain", "no existe"); return; }
  cors();
  server.streamFile(f, "application/json");
  f.close();
}

// ---------- entradas ----------
void resincronizarEntradas() {
  unsigned long now = millis();
  for (int i = 0; i < 4; i++) {
    bool n = (digitalRead(RF_PINS[i]) == HIGH);
    rfRaw[i] = rfEstable[i] = n;
    rfCambio[i] = now;
    bPrev[i] = digitalRead(BTN_PINS[i]);
  }
  for (int i = 0; i < 2; i++) {
    rfPend[i] = false;
    bool n = (digitalRead(SENSOR_PINS[i]) == HIGH);
    sRaw[i] = sEst[i] = n;
    sT[i] = now;
    sEtapa[i] = 0;
  }
  sensorBloqueado = -1;
}

// ---------- nube (EMQX) ----------
void publicarHist() {
  if (!mqtt.connected()) return;
  int a[200], n = min(listarIds(a, 200), 30);
  String s = "[";
  char b[640];
  bool p = true;
  for (int i = 0; i < n; i++) if (leerCabecera(a[i], b, sizeof(b))) { if (!p) s += ','; s += b; p = false; }
  s += "]";
  mqtt.beginPublish(tHist, s.length(), false);
  mqtt.write((const uint8_t*)s.c_str(), s.length());
  mqtt.endPublish();
}

void publicarPartido(int id) {
  if (!mqtt.connected()) return;
  char ruta[40];
  snprintf(ruta, sizeof(ruta), "%s/partido_%03d.json", DIRECTORIO, id);
  File f = sdOK ? SD.open(ruta, FILE_READ) : File();
  if (!f) return;
  mqtt.beginPublish(tMatch, f.size(), false);
  uint8_t buf[512];
  int r;
  while ((r = f.read(buf, sizeof(buf))) > 0) mqtt.write(buf, r);
  mqtt.endPublish();
  f.close();
}

void onMqtt(char*, byte* p, unsigned int n) {
  String c;
  for (unsigned i = 0; i < n && i < 40; i++) c += (char)p[i];
  origenActual = "APP";
  ejecutarComando(c);
}

void servirNube() {
  if (!wifiSsid.length() || WiFi.status() != WL_CONNECTED) return;
  unsigned long now = millis();
  if (!mqtt.connected()) {
    if (now - tMqtt < 5000) return;
    tMqtt = now;
    if (mqtt.connect(clientId, MQTT_USER, MQTT_PASS, tOnline, 1, true, "0")) {
      mqtt.publish(tOnline, "1", true);
      mqtt.subscribe(tCmd);
      ultEstado[0] = 0; tPub = 0;
    }
    return;
  }
  mqtt.loop();
  if (now - tChk < 100) return;
  tChk = now;
  char buf[360];
  construirEstado(buf, sizeof(buf));
  bool cambio = strcmp(buf, ultEstado) != 0;
  if ((cambio && now - tPub >= 250) || now - tPub >= 15000) {
    mqtt.publish(tEstado, buf, true);
    strcpy(ultEstado, buf);
    tPub = now;
  }
}

// ---------- pagina de configuracion WiFi ----------
const char WIFI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html><html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>WiFi del contador</title>
<style>body{font-family:system-ui,sans-serif;margin:0;background:#F4F7FC;color:#0B1020}header{background:linear-gradient(135deg,#0A1F7A,#0070E0);color:#fff;padding:18px;font-weight:700}main{padding:16px;max-width:480px;margin:auto}label{display:block;margin-top:14px;font-size:13px;color:#667085}input,select,button{width:100%;padding:13px;border-radius:12px;border:1px solid #E3E8F2;font-size:16px;margin-top:6px;box-sizing:border-box}button{background:#0070E0;color:#fff;border:0;font-weight:700;margin-top:18px}.c{background:#fff;border-radius:16px;padding:14px;font-size:14px;line-height:1.6;word-break:break-all}a{color:#0070E0}</style></head><body>
<header><img src="/img/logo-white.png" height="40" style="vertical-align:middle;margin-right:10px">WiFi del contador</header><main>
<div class="c" id="st">Cargando…</div>
<form method="POST" action="/wifi/guardar"><label>Redes encontradas</label><select id="ss" onchange="s.value=this.value"><option value="">Buscando…</option></select>
<label>Nombre de la red (SSID)</label><input name="s" id="s" required autocapitalize="off" autocomplete="off">
<label>Clave del WiFi</label><input name="p" type="password" autocomplete="off">
<button>Guardar y reiniciar</button></form></main>
<script>
fetch('/wifi/info').then(r=>r.json()).then(i=>{document.getElementById('st').innerHTML='Red guardada: <b>'+(i.ssid||'ninguna')+'</b><br>WiFi: <b>'+(i.wifi?'conectado':'sin conexión')+'</b> · Nube: <b>'+(i.nube?'en línea':'sin conexión')+'</b><br>Código del contador: <b>'+i.token+'</b><br><a href="'+i.link+'">Abrir en la app</a>'});
fetch('/wifi/scan').then(r=>r.json()).then(l=>{document.getElementById('ss').innerHTML='<option value="">Elige tu red…</option>'+l.map(x=>'<option>'+x.replace(/</g,'')+'</option>').join('')}).catch(()=>{});
</script></body></html>)rawliteral";

void atenderWifiInfo() {
  char b[300];
  snprintf(b, sizeof(b), "{\"ssid\":\"%s\",\"wifi\":%d,\"nube\":%d,\"token\":\"%s\",\"link\":\"%s/?c=%s\"}",
           wifiSsid.c_str(), WiFi.status() == WL_CONNECTED, mqtt.connected(), token, APP_URL, token);
  server.send(200, "application/json", b);
}

void atenderWifiScan() {
  int n = WiFi.scanNetworks();
  String s = "[";
  for (int i = 0; i < n; i++) {
    String nm = WiFi.SSID(i);
    if (!nm.length() || nm.indexOf('"') >= 0 || nm.indexOf('\\') >= 0) continue;
    if (s.length() > 1) s += ',';
    s += "\"" + nm + "\"";
  }
  s += "]";
  WiFi.scanDelete();
  server.send(200, "application/json", s);
}

void atenderWifiGuardar() {
  prefs.putString("ssid", server.arg("s"));
  prefs.putString("pass", server.arg("p"));
  server.send(200, "text/html; charset=utf-8", "<meta name=viewport content='width=device-width,initial-scale=1'><body style='font-family:sans-serif;text-align:center;padding:40px'><h2>Guardado ✔</h2><p>El contador se reiniciará y se conectará solo a la red de la cancha.<br>Ya puedes desconectarte de esta red.</p></body>");
  delay(1500);
  ESP.restart();
}

void calcularToken() {
  uint8_t mac[6], h[32];
  WiFi.macAddress(mac);
  char in[80];
  snprintf(in, sizeof(in), "%s%02X%02X%02X%02X%02X%02X", SALT_TOKEN, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  mbedtls_sha256((const uint8_t*)in, strlen(in), h, 0);
  for (int i = 0; i < 8; i++) sprintf(token + 2 * i, "%02x", h[i]);
}

void iniciarApp() {
  prefs.begin("padel", false);
  wifiSsid = prefs.getString("ssid", "");
  wifiPass = prefs.getString("pass", "");

  WiFi.mode(WIFI_AP_STA);
  calcularToken();
  uint8_t mac[6];
  WiFi.macAddress(mac);
  snprintf(apSSID, sizeof(apSSID), "Padel-%02X%02X", mac[4], mac[5]);
  WiFi.softAP(apSSID, AP_PASS, 6, 0, 4);
  dnsServer.start(53, "*", WiFi.softAPIP());
  if (wifiSsid.length()) WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());

  snprintf(tEstado, sizeof(tEstado), "padel/%s/estado", token);
  snprintf(tOnline, sizeof(tOnline), "padel/%s/online", token);
  snprintf(tCmd, sizeof(tCmd), "padel/%s/cmd", token);
  snprintf(tHist, sizeof(tHist), "padel/%s/hist", token);
  snprintf(tMatch, sizeof(tMatch), "padel/%s/match", token);
  snprintf(clientId, sizeof(clientId), "padel-%s", token);
  netTls.setInsecure();   // para validar el certificado: netTls.setCACert(<CA de EMQX>)
  netTls.setTimeout(4);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMqtt);
  mqtt.setBufferSize(1024);
  mqtt.setKeepAlive(20);

  server.on("/", HTTP_GET, []() { server.sendHeader("Cache-Control", "no-store"); server.send_P(200, "text/html", PAGINA_HTML); });
  server.on("/wifi", HTTP_GET, []() { server.send_P(200, "text/html", WIFI_HTML); });
  server.on("/wifi/info", HTTP_GET, atenderWifiInfo);
  server.on("/wifi/scan", HTTP_GET, atenderWifiScan);
  server.on("/wifi/guardar", HTTP_POST, atenderWifiGuardar);
  server.on("/img/logo-black.png", HTTP_GET, []() { server.sendHeader("Cache-Control", "max-age=86400"); server.send_P(200, "image/png", (PGM_P)IMG_LOGO_B, IMG_LOGO_B_LEN); });
  server.on("/img/logo-white.png", HTTP_GET, []() { server.sendHeader("Cache-Control", "max-age=86400"); server.send_P(200, "image/png", (PGM_P)IMG_LOGO_W, IMG_LOGO_W_LEN); });
  server.on("/img/favicon.png", HTTP_GET, []() { server.send_P(200, "image/png", (PGM_P)IMG_FAVICON, IMG_FAVICON_LEN); });
  server.on("/api/estado", HTTP_GET, enviarEstado);
  server.on("/api/cmd", HTTP_POST, atenderCmd);
  server.on("/api/hora", HTTP_POST, atenderHora);
  server.on("/api/partidos", HTTP_GET, atenderLista);
  server.on("/api/resumen", HTTP_GET, atenderResumen);
  server.on("/api/partido", HTTP_GET, atenderPartido);
  server.onNotFound([]() { server.sendHeader("Location", wifiSsid.length() ? "http://192.168.4.1/" : "http://192.168.4.1/wifi", true); server.send(302, "text/plain", ""); });
  server.begin();
}

void servirApp() {
  dnsServer.processNextRequest();
  server.handleClient();
  servirNube();
}
