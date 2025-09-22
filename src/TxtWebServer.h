#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <FS.h>
#include "TxtController.h"


// // WIFI SSID and INFORMATION
// const char* WIFI_SSID = "Smartfridge_01";
// const char* WIFI_PASSWD = "Wifi1299";

// WebServer server(80); // Crar la instancia del servidor web en el puerto 80

// TxtController file; // Creal la instancia del controlador de archivos

// void handleRoot(){
//     //Pagina simple HTML con botones
//     String html = R"HTML(
//     <!DOCTYPE html>
//     <html>
//         <head>
//             <title> Proximity Detection Log </title>
//             <meta name="viewport" content="width=device-width, initial-scale=1">
//             <meta charset="UTF-8">
//         </head>
//         <body style="font-family: system-ui; margin: 2rem;">
//             <h1>ESP32 Log de Detecciones</h1>
//             <p>
//                 <a href="/download"><button>Download detections.txt</button></a>
//                 <a href="/view" style="margin-left:12px;"><button>Ver en el navegador</button></a>
//             </p>
//         </body>
//     </html>)HTML";
//     server.send(200, "text/html", html);
// }
// void handleView(){
//     // Leer el contenido del archivo y mostrarlo directamente en el navegador
//     if(!SPIFFS.exists(file.path())){
//         server.send(400, "text/plain", "No detections log file found,");
//         return;
//     }
//     File file = SPIFFS.open(file.path(), FILE_READ);
//     server.streamFile(file, "text/plain"); // Strea, the file to the client
//     file.close();
// }
// void handleDownload(){
//     // Descargar el archivo de detecciones.txt
//     if (!SPIFFS.exists(file.path())) {
//     server.send(404, "text/plain", "No existe el archivo.");
//     return;
//     }
//     File f = SPIFFS.open(file.path(), FILE_READ);
//     // Fuerza descarga con nombre fijo
//     server.sendHeader("Content-Type", "text/plain");
//     server.sendHeader("Content-Disposition", "attachment; filename=\"detections.txt\"");
//     server.sendHeader("Cache-Control", "no-cache");
//     server.streamFile(f, "text/plain");
//     f.close();
// }

extern const char* WIFI_SSID;
extern const char* WIFI_PASSWD;

extern WebServer server;
extern TxtController file;

void handleRoot();
void handleView();
void handleDownload();

// Helper de conexión WiFi
void connectWifi();
