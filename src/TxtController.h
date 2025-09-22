#pragma once
#include <FS.h>
#include <SPIFFS.h>
#include <Arduino.h>

/*

    ============ TXT CONTROLLER CLASS ============
    Esat clase manejara la creacion y gestion de un archivo de texto efuera de la memoria del ESP32 siendo un archivo aparte para almacenar las detecciones de proximidad.
    ==============================================
    Respinsabilidades:
    1. Creear y abrir un archivo de texto ubicado en /data/logs/detections.txt
    2. funcion para agregar nueva linea de deteccion
    3. Funcion para leer todo el contenido

*/
class TxtController {
  private:
    const char* filePath = "/logs/detections.txt";

  public:
    TxtController() {}

    // Inicializar SPIFFS y crear archivo si no existe
    void begin() {
      if (!SPIFFS.begin(true))
      {
        Serial.println("Error montando SPIFFS");
        return;
      }

      // Siempre abrir en FILE_WRITE (sin APPEND) → sobreescribe
      File file = SPIFFS.open(filePath, FILE_WRITE);
      if (!file)
      {
        Serial.println("Error creando archivo");
        return;
      }
      file.println("Detections Logs (new session)");
      file.close();

      Serial.println(String("Archivo reiniciado en: ") + filePath);
    }

    // Agregar una detección
    void append(unsigned long distance, const String& timestamp, int totalDetections) {
      File file = SPIFFS.open(filePath, FILE_APPEND);
      if (!file) {
        Serial.println("Error abriendo archivo para escribir");
        return;
      }
      file.printf("Detection %d: Distance = %lu cm, Time = %s\n",
                  totalDetections, distance, timestamp.c_str());
      file.close();
    }

    // Leer todo el contenido
    String readAll() {
      File file = SPIFFS.open(filePath, FILE_READ);
      if (!file) {
        return "No file";
      }
      String out;
      while (file.available()) {
        out += (char)file.read();
      }
      file.close();
      return out;
    }

    // Obtener la ruta (útil para tu WebServer)
    const char* path() const { return filePath; }
};
