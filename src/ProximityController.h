#pragma once
#include <Arduino.h>
#include "UltraSonicSensor.h"
#include "BleNotifier.h"
#include "LedController.h"
#include "TxtController.h"

/*

    ============ PROXIMITY CONTROLLER CLASS ============
    Esta clase maneja la logica de proximidad usando el sensor ultrasonico y el notificador BLE.
    ================================================
    responsabilidades:
    1. Pedir al sesnor medir la distancia
    2. Decidir si la disatncia es menor al umbral para generar una deteccion
    3. Aplicar un cooldown para evitar notificaciones repetitivas
    4. Notificar via BLE si se detecta un objeto cercano
    5. Incluir la hora del evento en la notificacion


    Proceso:
    1. Configurar el sensor ultrasonico y el notificador BLE en el constructor.
    2. En el metodo checkProximity(), medir la distancia usando el sensor ultrasonico.
    3. Si la distancia es menor que un umbral definido (e.g., 10 cm), enviar una notificacion BLE
       con la distancia medida y la hora del evento en formato JSON.
    4. Usar un intervalo de tiempo para evitar notificaciones repetitivas en un corto periodo.

*/

class ProximityController {
    private:
        // Dependencias
        UltraSonicSensor sensor; //Referencia al sensor ultrasonico
        BleNotifier& notifier; // Referencia al notificador BLE
        LedController     led{2}; // Controlador del LED integrado
        TxtController file = TxtController(); // Controlador del archivo de texto

        // Parametros configurables
        unsigned long threshold; // Umbral de disatncia en cm para detectar la proximidad
        uint32_t cooldownMs; // Tiempo de espera entre notificaciones en ms
        unsigned confrimRequired; // Numero de lecturas consecutivas por debajo del umbral para confirmar la deteccion
        uint32_t dwellMs; // Tiempo que el objeto debe estar dentro del umbral para confirmar la deteccion

        //Parametros internos
        uint32_t totalDetections = 0; // Contador total de detecciones

        // Estado interno
        unsigned long lastNotificationTime; // Tiempo de la ultima notificacion en ms
        bool armed; // Indica si el sistema esta listo para detectar proximidad
        bool isUnder; // Indica si la ultima lectura estuvo por debajo del umbral
        uint32_t underSince; // Tiempo desde que la lectura esta por debajo del umbral
        unsigned confirmCount; // Contador de lecturas consecutivas por debajo del umbral

        String uptimeHHMMSS(unsigned long ms) {
            unsigned long seconds = ms / 1000;
            unsigned long hours = seconds / 3600;
            seconds %= 3600;
            unsigned long minutes = seconds / 60;
            seconds %= 60;
            char buffer[16];
            snprintf(buffer, sizeof(buffer), "%02lu:%02lu:%02lu", hours, minutes, seconds);
            return String(buffer);
        }

    public:
        ProximityController(UltraSonicSensor& sensor, BleNotifier& notifier, unsigned long threshold = 10, uint32_t cooldownMs = 5000, unsigned confirmRequired = 1, uint32_t dwellMs = 3000) // umbral por defecto de 10 cm, cooldown de 5 segundos, 1 lectura requerida, 3 segundos de dwell
            : sensor(sensor), notifier(notifier), threshold(threshold), cooldownMs(cooldownMs),
              lastNotificationTime(0), confirmCount(0), confrimRequired(confirmRequired), dwellMs(dwellMs) {}
        
        // begin inicializa el sensor ultrasonico
        void begin() {
            sensor.begin();
            notifier.begin();
            led.begin();
            file.begin();
        }
        // checkProximity mide la distancia y notifica si se detecta un objeto cercano
        void tick(){
            unsigned long distance = sensor.readCm(); //Mide la dsiatncia y7 la devuelve en cm
            unsigned long currentTime = millis(); // Tiempo actual en ms

            bool rawUnder = (distance != 65535 && distance > 0 && distance < threshold);

            // Logica de confirmacion
            // Si la lectura esta por debajo del umbral, incrementar el contador de confirmacion
            if(rawUnder){
                if(!isUnder){
                    Serial.println("Object detected within threshold: " + String(distance) + "cm");
                    isUnder = true;
                    underSince = currentTime;
                    confirmCount = 1; // Primera lectura por debajo del umbral
                } else {
                    if(confirmCount < confrimRequired){
                        Serial.println("Confirming proximity... (" + String(confirmCount+1) + "/" + String(confrimRequired) + ")");
                        confirmCount++;
                    }
                }
            } else {
                // Reiniciar si la lectura esta por encima del umbral
                if(isUnder) Serial.println("Object moved out of threshold.");
                isUnder = false;
                confirmCount = 0;
                underSince = 0;
                armed = true; // Re-armar el sistema
            }

            bool dwell0k = isUnder && (currentTime - underSince >= dwellMs);
            bool confrimed = (confirmCount >= confrimRequired);
            bool detected = dwell0k && confrimed;

            // Control del LED integrado
            if(!rawUnder){
                // Clearar el LED si no hay objeto cercano
                if(led.getMode()!= LedController::Mode::Off) led.turnOff(); // Apagar el LED cuando no hay objeto cercano

            } else if (!detected){
                //bajo el umbral pero no confirmado
                led.blink(120, 880); // Parpadeo lento mientras se confirma
            } else {
                // Objeto cercano confirmado
                Serial.println("Proximity confirmed.");
                totalDetections++;
                Serial.println("Total detections: " + String(totalDetections));
                // Mantener el LED encendido
                if(led.getMode() != LedController::Mode::On) led.turnOn(); // Encender el LED cuando se detecta un objeto cercano
            }

            //Si se detecta proximidad y el cooldown ha pasado, enviar notificacion
            if (detected && armed && (currentTime - lastNotificationTime >= cooldownMs)){
                // Crear el json de la notificacion
                String msg = "d=" + String(distance) + "cm\nt=" + uptimeHHMMSS(millis());
                String jsonData = "{\"distance_cm\": " + String(distance) +
                                   ", \"uptime\": \"" + uptimeHHMMSS(currentTime) +
                                   "\", \"total_detections\": " + String(totalDetections) + "}";
                Serial.println("Proximity detected! Notifying with data: " + jsonData); // Imprime los datos a notificar en el monitor serial
                notifier.notify(jsonData); // Envia la notificacion via BLE
                armed = false; // Desarmar el sistema hasta que el objeto se aleje
                lastNotificationTime = currentTime; // Actualizar el tiempo de la ultima notificacion

                // Duardar el evento en el archivo de texto
                file.append(distance, uptimeHHMMSS(millis()), totalDetections);
                Serial.println("Event logged to file.");

            }
            
            led.tick(); // Actualiza el estado del LED
        }

        // Setters para ajustar los parametros en tiempo de ejecucion
        void setThreshold(unsigned long newThreshold) { threshold = newThreshold; }
        void setCooldown(uint32_t newCooldownMs) { cooldownMs = newCooldownMs; }
        void setConfirmRequired(unsigned newConfirmRequired) { confrimRequired = max<uint8_t>(1, newConfirmRequired); } // Al menos 1 lectura requerida
    };