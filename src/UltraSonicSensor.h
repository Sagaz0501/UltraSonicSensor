#pragma once
#include <Arduino.h>

/*

    ============ ULTRASONIC SENSOR CLASS ============
    esat clase esat disenada pra manejar el sesnor ultrasonico HC-SR04
    medir la disatncia y devolver el valor en cm para usar en el prohrama principal.
    ================================================
    Proceso:
    1. Configurar los pines TRIG y ECHO en el constructor.
    2. En el metodo measureDistance(), enviar un pulso de 10 microsegundos al pin TRIG, esto
       inicia la medicion de distancia.
    3. Leer el pin ECHO para medir el tiempo que tarda en recibir el eco.
    4. Calcular la distancia en cm usando la formula: distancia = (tiempo / 2) / 29.1
       (dividimos entre 2 porque el tiempo es de ida y vuelta, y 29.1 es la velocidad del sonido en cm/us).
    5. Devolver la distancia medida en cm.

*/

class UltraSonicSensor {
    private:
        int trigPin; // Pin TRIG del sensor
        int echoPin; // Pin ECHO del sensor
        int pinLed; // Pin del LED integrado (opcional)
        unsigned long timeout; // Tiempo maximo para esperar el eco en microsegundos
    public:
        UltraSonicSensor(int trig, int echo, unsigned long timeout = 30000UL, int led = 19) // 30 ms por defecto
        {
            pinLed = led;
            trigPin = trig;
            echoPin = echo;
            this->timeout = timeout; // 30 ms por defecto a menos que se especifique otro valor
        }

        void begin(){
            pinMode(trigPin, OUTPUT);
            pinMode(echoPin, INPUT);
            pinMode(pinLed, OUTPUT);
            digitalWrite(pinLed, LOW); // Asegurarse de que el LED este apagado al iniciar
        }

        // ===== Mide la distancia y devuelve el valor en cm ===== //
        unsigned long readCm(){
            // Envair un pulso de 10 microsegundos al pin TRIG
            digitalWrite(trigPin, HIGH); // e.g: esto enciende el pin TRIG
            delayMicroseconds(10); // Mantener el pin TRIG en HIGH por 10 microsegundos
            digitalWrite(trigPin, LOW); // apagar el pin TRIG depues del pulso

            // Leer el pin echo y medirt el tiempo en el que tarda en resicivir el eco de vuelta
            unsigned long duration = pulseIn(echoPin, HIGH, timeout); // si pasa el timeout, duration sera 0 si no se recibe eco

            // Calcular la distancia en cm
            return (unsigned long)(duration / 2.0 / 29.1); // Dividir entre 2 porque el tiempo es de ida y vuelta
        }
};            
