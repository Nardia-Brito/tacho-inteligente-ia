# Conexiones del circuito

Pines según [`esp32/tacho_inteligente/tacho_inteligente.ino`](../esp32/tacho_inteligente/tacho_inteligente.ino).
Todas las tierras (GND) van unidas: ESP32, fuente de 5 V y módulos.

## Resumen de pines del ESP32

| Pin ESP32 | Conectado a | Función |
|---|---|---|
| D5  | HC-SR04 TRIG | Disparo del ultrasónico |
| D18 | HC-SR04 ECHO | Lectura del eco (se recomienda divisor 1 kΩ / 2 kΩ para bajar de 5 V a 3.3 V) |
| D4  | Servo (señal) | Abre y cierra la tapa |
| D26 | Botón | Confirmar vaciado (INPUT_PULLUP, va a GND) |
| D32 | HX711 DT (DOUT) | Datos de la celda de carga |
| D33 | HX711 SCK | Reloj de la celda de carga |
| D21 | LCD SDA | Datos I2C |
| D22 | LCD SCL | Reloj I2C |

## Celda de carga → HX711

| Cable de la celda | Pin del HX711 |
|---|---|
| Rojo | E+ |
| Negro | E− |
| Blanco | A− |
| Verde | A+ |

## HX711 → ESP32

| HX711 | ESP32 |
|---|---|
| VCC | 3.3 V |
| GND | GND |
| DT | D32 |
| SCK | D33 |

## Sensor ultrasónico HC-SR04

| Pata | Conectar a |
|---|---|
| VCC | 5 V (fuente externa) |
| GND | GND |
| TRIG | D5 |
| ECHO | D18 (recomendado: divisor de tensión, 1 kΩ en serie y 2 kΩ a GND) |

## Servo

| Cable | Conectar a |
|---|---|
| Rojo | 5 V (fuente externa) |
| Marrón / negro | GND |
| Naranja / amarillo | D4 |

## LCD 16×2 con I2C (0x27)

| Pata | Conectar a |
|---|---|
| VCC | 5 V |
| GND | GND |
| SDA | D21 |
| SCL | D22 |

## Alimentación

- **Fuente AC/DC de 5 V** a los rieles de la protoboard: alimenta servo, LCD y ultrasónico.
- **ESP32** por USB.
- **Raspberry Pi 5** con su propio cargador, conectada a la misma red Wi-Fi que el ESP32.
