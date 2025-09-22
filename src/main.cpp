#include <Arduino.h>
#include "PinsConfig.h"
#include "UltraSonicSensor.h"
#include "BleNotifier.h"
#include "ProximityController.h"
#include "LedController.h"
#include "TxtWebServer.h"


// UUIDs para el servicio y las caracteristicas BLE
const char* serviceUUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
const char* txUUID = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

// crear instancias globales del sensor ultrasonico y el notificador BLE
UltraSonicSensor ultrasonicSensor(pin_trig, pin_echo);
BleNotifier bleNotifier("ESP32-ProximitySensor", serviceUUID, txUUID);
ProximityController pxController(ultrasonicSensor, bleNotifier, 10, 5000, 3); // umbral 10cm, cooldown 5s, confirmar con 3 lecturas


void setup() {
  Serial.begin(115200);
  delay(300); // Esperar un poco a que el monitor serial inicie
  bleNotifier.begin(); // Iniciar el notificador BLE
  bleNotifier.startAdvertising(); // Iniciar la publicidad BLE
  Serial.println("Esperando conexion BLE ...");

  // Esperar hasat que dispositivo se conecte 120000 ms 2 minutos
  if(!bleNotifier.waitforConnection(120000)){
    Serial.println("Desconexion por timeout");
    // Si no se conecta nadie, reiniciar el ESP32
    Serial.println("Reiniciando...");
    delay(2000);
    ESP.restart();
  }

  Serial.println("Dispositivo BLE conectado");
  Serial.println("Iniciando sistema de deteccion de proximidad...");
  Serial.println("Iniciando sistema de archivos SPIFFS...");

  // Iniciarl el archivo txt o crear si no existe
  file.begin();

  connectWifi(); // Conectar a la red Wifi

  server.on("/",          handleRoot);
  server.on("/view",      handleView);
  server.on("/download",  handleDownload);
  server.begin();
  Serial.println("Servidor web listo!");

  pxController.begin(); // Inicializa el controlador de proximidad
  Serial.println("Proximity Sensor with BLE Notifier Initialized");
}

unsigned long lastSensorCheck = 0;

void loop() {
  server.handleClient(); // Maneja las peticiones del servidor web
  // Siempre refrescar el LED (cada pocos ms)
  bleNotifier.tickLed();

  if(!bleNotifier.isConnected()){
    delay(50);
    return; // Si no hay conexion BLE, no hacer nada mas
  }

  // Solo correr la lógica de proximidad cada 1 segundo
  unsigned long now = millis();
  if (now - lastSensorCheck >= 1000) {   // 1000 ms = 1 segundo
    pxController.tick();
    lastSensorCheck = now;
  }

  delay(10); // respiro pequeño para no saturar la CPU
}


