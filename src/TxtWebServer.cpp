#include "TxtWebServer.h"
#include <FS.h>
#include <SPIFFS.h>

// ====== Define aquí, una sola vez ======
const char* WIFI_SSID   = "Smartfridge_01";
const char* WIFI_PASSWD = "Wifi1299";

WebServer server(80);
TxtController file;

// ====== WiFi ======
void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWD);
  Serial.println("Connecting to WiFi ...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected to WiFi. IP: ");
  Serial.println(WiFi.localIP());
}

// ====== Handlers ======
void handleRoot() {
  // Página simple con botones
  const char html[] PROGMEM = R"HTML(
  <!DOCTYPE html>
  <html>
    <head>
      <title>Proximity Detection Log</title>
      <meta name="viewport" content="width=device-width, initial-scale=1">
      <meta charset="UTF-8">
    </head>
    <body style="font-family: system-ui; margin: 2rem;">
      <h1>ESP32 Log de Detecciones</h1>
      <p>
        <a href="/download"><button>Download detections.txt</button></a>
        <a href="/view" style="margin-left:12px;"><button>Ver en el navegador</button></a>
      </p>
    </body>
  </html>
  )HTML";
  server.send(200, "text/html", html);
}

void handleView() {
  if (!SPIFFS.exists(file.path())) {
    server.send(404, "text/plain", "No existe el archivo.");
    return;
  }
  File f = SPIFFS.open(file.path(), FILE_READ);
  if (!f) {
    server.send(500, "text/plain", "Error abriendo archivo.");
    return;
  }
  server.streamFile(f, "text/plain");
  f.close();
}

void handleDownload() {
  if (!SPIFFS.exists(file.path())) {
    server.send(404, "text/plain", "No existe el archivo.");
    return;
  }
  File f = SPIFFS.open(file.path(), FILE_READ);
  if (!f) {
    server.send(500, "text/plain", "Error abriendo archivo.");
    return;
  }
  // Fuerza descarga
  server.sendHeader("Content-Type", "text/plain");
  server.sendHeader("Content-Disposition", "attachment; filename=\"detections.txt\"");
  server.sendHeader("Cache-Control", "no-cache");
  server.streamFile(f, "text/plain");
  f.close();
}