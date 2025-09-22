#pragma once
#include <Arduino.h>

/*
  LED CONTROLLER (refinado)
  - Soporta LED activo-alto/bajo.
  - Modos: Off, On, Blink (on/off configurables), Heartbeat.
  - No bloqueante (usa millis).
  - Utiliza arrays constexpr para heartbeat (sin costo en tiempo de ejecución).
*/

class LedController {
public:
  enum class Mode : uint8_t {
    Off,
    On,
    Blink,
    Heartbeat
  };

  // pin: GPIO del LED. activeLow: true si el LED se enciende con LOW.
  explicit LedController(int pin, bool activeLow = false)
  : _pin(pin), _activeLow(activeLow) {}

  void begin() {
    pinMode(_pin, OUTPUT);
    setMode(Mode::Off);  // estado seguro
  }

  // ---- APIs de alto nivel ----
  void turnOff() { setMode(Mode::Off); }
  void turnOn()  { setMode(Mode::On);  }

  // Parpadeo con tiempos (ms). Se validan a mínimo 1 ms.
  void blink(unsigned long onMs = 200, unsigned long offMs = 800) {
    _onMs  = onMs  ? onMs  : 1;
    _offMs = offMs ? offMs : 1;
    setMode(Mode::Blink);
  }

  // Parpadeo por frecuencia y duty (0.0–1.0)
  void blinkHz(float hz, float duty = 0.1f) {
    if (hz <= 0.0f) { blink(); return; }
    if (duty < 0.0f) duty = 0.0f;
    if (duty > 1.0f) duty = 1.0f;
    const float periodMs = 1000.0f / hz;
    const unsigned long onMs  = (unsigned long)max(1.0f, periodMs * duty);
    const unsigned long offMs = (unsigned long)max(1.0f, periodMs - onMs);
    blink(onMs, offMs);
  }

  // Latido (útil para fallo)
  void heartbeat() { setMode(Mode::Heartbeat); }

  // Cambia si tu LED es activo-bajo/alto en runtime
  void setActiveLow(bool v) {
    _activeLow = v;
    // Reaplicar estado actual al pin
    switch (_mode) {
      case Mode::Off:       _apply(false); break;
      case Mode::On:        _apply(true);  break;
      case Mode::Blink:     _apply(true);  break;   // arranque ON
      case Mode::Heartbeat: _apply(true);  break;   // primer pulso
    }
  }

  Mode getMode() const { return _mode; }

  // Llamar periódicamente desde loop()
  void tick() {
    const unsigned long now = millis();

    switch (_mode) {
      case Mode::Off:
        _apply(false);
        break;

      case Mode::On:
        _apply(true);
        break;

      case Mode::Blink: {
        if (_phaseOn) {
          if (now - _phaseStart >= _onMs) {
            _phaseOn = false;
            _phaseStart = now;
          }
        } else {
          if (now - _phaseStart >= _offMs) {
            _phaseOn = true;
            _phaseStart = now;
          }
        }
        _apply(_phaseOn);
        break;
      }

      case Mode::Heartbeat: {
        // Patrón: corto (100) – pausa (100) – corto (100) – pausa (300) – pausa larga (1400)
        // Total ≈ 2000 ms
        static constexpr unsigned short ON_SEG [] = {100,   0, 100,   0,   0};
        static constexpr unsigned short OFF_SEG[] = {100, 100, 300, 1400, 100}; // último 100 para reinicio limpio
        if (now - _phaseStart >= (_phaseOn ? ON_SEG[_hbIndex] : OFF_SEG[_hbIndex])) {
          _phaseOn = !_phaseOn;
          _phaseStart = now;
          if (!_phaseOn) { // al terminar un ON avanzamos índice
            _hbIndex = (uint8_t)((_hbIndex + 1) % (sizeof(ON_SEG)/sizeof(ON_SEG[0])));
          }
        }
        const bool logicalOn = (_phaseOn && ON_SEG[_hbIndex] > 0);
        _apply(logicalOn);
        break;
      }
    }
  }

  // Cambia modo y reinicia fase
  void setMode(Mode newMode) {
    if (_mode == newMode) return;
    _mode = newMode;
    _phaseStart = millis();
    _phaseOn = true;
    _hbIndex = 0;
    // Aplica inmediatamente el estado inicial
    switch (_mode) {
      case Mode::Off:       _apply(false); break;
      case Mode::On:        _apply(true);  break;
      case Mode::Blink:     _apply(true);  break;   // arranque ON
      case Mode::Heartbeat: _apply(true);  break;   // primer pulso
    }
  }

private:
  // Mapea encendido lógico a nivel eléctrico (activo-alto/bajo)
  void _apply(bool logicalOn) {
    const bool level = _activeLow ? !logicalOn : logicalOn;
    digitalWrite(_pin, level ? HIGH : LOW);
  }

  const int   _pin;
  bool        _activeLow = false;

  Mode        _mode = Mode::Off;

  // Blink
  unsigned long _onMs  = 200;
  unsigned long _offMs = 800;

  // Fases temporales
  unsigned long _phaseStart = 0;
  bool          _phaseOn    = true;

  // Heartbeat
  uint8_t       _hbIndex    = 0;
};
