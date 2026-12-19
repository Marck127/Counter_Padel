// ====== Configura SOLO este archivo antes de compilar ======
#define MQTT_HOST  "xxxxxxxx.ala.us-east-1.emqxsl.com"   // Deployment > Overview > Connection (EMQX Serverless)
#define MQTT_PORT  8883
#define MQTT_USER  "contador"       // usuario de los CONTADORES (Authentication)
#define MQTT_PASS  "clave-contador"
#define APP_URL    "https://tu-app.pages.dev"    // donde alojes la app (sin / final)
#define SALT_TOKEN "cambia-esto-por-una-frase-secreta-larga"  // el mismo valor en tools/etiqueta.py
