#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "LedController.h" 

/*

    ============ BLE NOTIFIER CLASS ============
    Esat clase manejara la comunicacion BLE para notificar la disatncica y la hora del evento
    =============================================
    Se ultilizara el servicio BLE con una caracteristica "notify"   para enviar los datos al dispositivo central (e.g., un smartphone).

    NimBLEDevice-Arduino library se usara para manejar la comunicacion BLE. es de menoor consumo de RAM/flash que la libreria oficial de Arduino.

    flujo:
    init(name) - Inicializa el dispositivo BLE con el nombre proporcionado.
    createService(UUID) - Crea el servicio BLE
    createCharacteristic(UUID) - Crea la caracteristica BLE con notificaciones habilitadas.
    start() - Inicia el servicio BLE y comienza a anunciar.
    notify(Json) - Envia una notificacion con los datos proporcionados en formato JSON.

*/

class BleNotifier : public NimBLEServerCallbacks {
    private:
        LedController led{19}; // Controlador del LED integrado en el ESP32 (pin 2)

        const char* name; // Nombre del dispositivo BLE
        const char* serviceUUID; // UUID del servicio BLE
        const char* txUuid; // UUID de la caracteristica de notificacion


        NimBLEServer* server; // Servidor BLE
        NimBLEService* service; // Servicio BLE
        NimBLECharacteristic* txCharacteristic; // Caracteristica de notificacion
        NimBLEAdvertising*    adv             = nullptr;


        volatile bool connected = false; // Estado de conexion

        enum class LedState : uint8_t {Waiting, Connected, Pulse };
            LedState ledState = LedState::Waiting; // Estado actual del LED
            bool pulsing = false; // Indica si el LED esta en modo pulso
            uint32_t pulseUntil = 0; // millis() hasta que el pulso debe continuar
        
    public:
        BleNotifier(const char* name, const char* service, const char* tx)
            : name(name), serviceUUID(service), txUuid(tx),
              server(nullptr), service(nullptr), txCharacteristic(nullptr) {}
              // Constructor nullea los punteros a nullptr para evitar errores

        // ===== Inicializa el dispositivo BLE con el nombre proporcionado ===== //
        void begin(){
            led.begin(); // Inicializa el controlador del LED
            ledState = LedState::Waiting;
            led.blink(200, 800); // Parpadeo lento para indicar que el dispositivo esta listo
            NimBLEDevice::init(name);
            NimBLEDevice::setMTU(247);
            NimBLEDevice::setPower(ESP_PWR_LVL_P9); // Establece la potencia de transmision al maximo

            // Configura el servidor BLE y el servicio
            server = NimBLEDevice::createServer(); // Crea el servidor BLE
            server->setCallbacks(this); // Configura los callbacks para manejar conexiones
            service = server->createService(serviceUUID); // Crea el servicio con el UUID proporcionado
            txCharacteristic = service->createCharacteristic(txUuid, NIMBLE_PROPERTY::NOTIFY); // Caracteristica de notificacion
            service->start();

            // Configura la publicidad BLE
            adv = NimBLEDevice::getAdvertising();
            adv->addServiceUUID(serviceUUID); // Anuncia el servicio
            adv->setScanResponse(true); // Habilita la respuesta a escaneos
            adv->start(); // Inicia la publicidad

            Serial.println("BLE Notifier started, advertising as: " + String(name));
        }
        // ===== Inicia la publicidad BLE ===== //
        void startAdvertising() {
            if (adv) adv->start();
        }
        // Bloquiar hasta que un dispositivo se conecte
        bool waitforConnection(uint32_t timeoutMs = 0){
            uint32_t start = millis();
            while(!connected){
                if(timeoutMs && (millis() - start >= timeoutMs)) return false;
                tickLed();
                delay(50);
            }
            return true;
        }
        // ===== Envia una notificacion con los datos proporcionados en formato JSON ===== //
        void notify(const String& jsonData){
            // Evita notificar si no hay dispositivos conectados
            Serial.println("Notifying...");
            Serial.println(jsonData);
            if(!connected || txCharacteristic == nullptr) return;

            // Actualizar el valor
            txCharacteristic->setValue((uint8_t*)jsonData.c_str(), jsonData.length());
            // Enviar la notificacion
            txCharacteristic->notify();

            // Pulso del LED para indicar notificacion enviada
            pulsing = true;
            pulseUntil = millis() + 100; // Pulso de 100 ms
            ledState = LedState::Pulse;
            led.blink(50, 50); // Parpadeo rapido para indicar notificacion
        }


        uint16_t effectivePayload()
        {
            uint16_t mtu = NimBLEDevice::getMTU();
            if (mtu < 23)
                mtu = 23;
            return mtu - 3; // ATT payload útil
        }

        void notifyChunked(const uint8_t *data, size_t len)
        {
            if (!connected || !txCharacteristic)
                return;
            const uint16_t MAX = effectivePayload(); // típicamente 20 si no negocia
            size_t i = 0;
            while (i < len)
            {
                size_t n = (len - i > MAX) ? MAX : (len - i);
                txCharacteristic->setValue((uint8_t *)data + i, n);
                txCharacteristic->notify();
                i += n;
                delay(3);
            }
        }

        void notifyString(const String &s)
        {
            notifyChunked((const uint8_t *)s.c_str(), s.length());
        }

        // ===== Verifica si hay dispositivos conectados ===== //
        bool isConnected(){
            return connected;
        }

        // ===== Implementacion de los callbacks de NimBLEServerCallbacks ===== //
        void onConnect(NimBLEServer* pServer) override {
            connected = true;
            Serial.println("Device connected");
            NimBLEDevice::getAdvertising()->stop(); // Detiene la publicidad al conectarse un dispositivo

            if(!pulsing){
                ledState = LedState::Connected;
                led.turnOn(); // LED encendido fijo para indicar conexion establecida
            }
        }

        void onDisconnect(NimBLEServer* pServer) override {
            connected = false;
            Serial.println("Device Disconnected");
            NimBLEDevice::getAdvertising()->start(); // Reinicia la publicidad al desconectarse

            ledState = LedState::Waiting;
            pulsing = false;
            led.blink(200, 800); // Parpadeo lento para indicar que el dispositivo esta listo
        }
        void tickLed() {
            //Gestion del esatdo del led.
            if(pulsing && millis() >= pulseUntil){
                pulsing = false;
                if(connected){
                    ledState = LedState::Connected;
                    led.turnOn(); // LED encendido fijo para indicar conexion establecida
                } else {
                    ledState = LedState::Waiting;
                    led.blink(200, 800); // Parpadeo lento para indicar que el dispositivo esta listo
                }
            }
            led.tick(); // Actualiza el estado del LED
        }
};