/*
 * Tacho inteligente con IA local: firmware del ESP32
 * ---------------------------------------------------
 * - Mide el peso de la basura (celda de carga + HX711) y el nivel (HC-SR04).
 * - Cierra la tapa con un servo cuando el tacho está lleno por peso o por volumen.
 * - Tras presionar el botón, abre la tapa en "modo vaciado" y vuelve a tarar.
 * - Cada 10 s envía {"nivel": %, "peso": kg} por HTTP POST a la Raspberry Pi.
 *
 * Librerías: LiquidCrystal I2C, ESP32Servo, HX711 (Bogdan Necula).
 * Antes de subir: cambia WIFI_SSID, WIFI_PASSWORD y la IP de la Raspberry Pi.
 * Conexiones en docs/conexiones.md
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include "HX711.h"
#include <WiFi.h>
#include <HTTPClient.h>

// ==========================================
// 1. CONFIGURACIÓN DE RED (Wi-Fi & Servidor)
// ==========================================
const char* ssid = "TU_RED_WIFI";
const char* password = "TU_CONTRASENA";
const char* serverName = "http://IP_DE_LA_RASPBERRY:5000/datos";

unsigned long ultimoEnvio = 0;
const long intervaloEnvio = 10000; // Envía un reporte cada 10 segundos

// ==========================================
// 2. DEFINICIÓN DE PINES
// ==========================================
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int SERVO_PIN = 4;
const int BOTON_PIN = 26;

const int LOADCELL_DOUT_PIN = 32;
const int LOADCELL_SCK_PIN = 33;

// ==========================================
// 3. PARÁMETROS CONFIGURABLES
// ==========================================
const float PESO_MAXIMO = 1.0;
const int DISTANCIA_MINIMA = 10;
const int DISTANCIA_MAX_TACHO = 30;

const int ANGULO_ABIERTO = 180;
const int ANGULO_CERRADO = 90;

const float FACTOR_CALIBRACION = 564200.00;

// ==========================================
// 4. OBJETOS
// ==========================================
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servoTapa;
HX711 scale;

int medirDistancia() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duracion = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duracion == 0) return 999;
  return duracion * 0.034 / 2;
}

float leerPesoSeguro() {
  if (scale.is_ready()) {
    float p = scale.get_units(3);
    if (p < 0.02) p = 0.00;
    return p;
  }
  return 0.0;
}

void enviarDatosServidor(float peso, int distancia) {
  if (WiFi.status() == WL_CONNECTED) {
    int nivel_porcentaje = map(distancia, DISTANCIA_MAX_TACHO, DISTANCIA_MINIMA, 0, 100);
    nivel_porcentaje = constrain(nivel_porcentaje, 0, 100);

    WiFiClient client;
    HTTPClient http;

    http.begin(client, serverName);
    http.addHeader("Content-Type", "application/json");

    String jsonG = "{\"nivel\": " + String(nivel_porcentaje) + ", \"peso\": " + String(peso) + "}";

    int codigoRespuesta = http.POST(jsonG);
    if (codigoRespuesta > 0) {
      Serial.println("Datos sincronizados con la Raspberry Pi.");
    } else {
      Serial.print("Error al enviar HTTP: ");
      Serial.println(codigoRespuesta);
    }
    http.end();
  }
}

// Envía datos sin importar en qué parte del programa esté esperando
void enviarDatosPeriodicamente() {
  unsigned long tiempoActual = millis();
  if (tiempoActual - ultimoEnvio >= intervaloEnvio) {
    ultimoEnvio = tiempoActual;
    float peso_actual = leerPesoSeguro();
    int distancia_cm = medirDistancia();
    enviarDatosServidor(peso_actual, distancia_cm);
  }
}

// ==========================================
// MODO VACIADO DEL TACHO
// ==========================================
void esperarVaciado() {
  servoTapa.write(ANGULO_ABIERTO);
  delay(400);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Modo Vaciado    ");
  lcd.setCursor(0, 1);
  lcd.print("Retire la bolsa ");
  Serial.println("MODO: Vaciado activo. Tapa en 180°. Esperando retiro de bolsa...");

  while (true) {
    enviarDatosPeriodicamente();
    servoTapa.write(ANGULO_ABIERTO);

    float peso_actual = leerPesoSeguro();
    int distancia_cm = medirDistancia();

    if (peso_actual < (PESO_MAXIMO - 0.2) && distancia_cm > DISTANCIA_MINIMA) {
      Serial.println("Basura retirada. Reiniciando tara...");

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Tacho Vaciado   ");
      lcd.setCursor(0, 1);
      lcd.print("Tarando peso... ");

      delay(1500);
      if (scale.is_ready()) {
        scale.tare(10);
      }

      enviarDatosServidor(0.0, DISTANCIA_MAX_TACHO);
      break;
    }
    delay(100);
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BOTON_PIN, INPUT_PULLUP);

  ESP32PWM::allocateTimer(0);
  servoTapa.setPeriodHertz(50);
  servoTapa.attach(SERVO_PIN, 500, 2400);
  servoTapa.write(ANGULO_ABIERTO);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Conectando WiFi");

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Conectado!");
  delay(1000);

  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  while (!scale.is_ready()) {
    delay(100);
  }

  scale.set_scale(FACTOR_CALIBRACION);
  scale.tare(15);

  delay(1000);
  lcd.clear();
}

void loop() {
  float peso_actual = leerPesoSeguro();
  int distancia_cm = medirDistancia();

  enviarDatosPeriodicamente();

  // Lleno por peso
  bool superoPeso = peso_actual >= (PESO_MAXIMO - 0.2);

  if (superoPeso) {
    servoTapa.write(ANGULO_CERRADO);
    lcd.setCursor(0, 0);
    lcd.print("!PESO MAXIMO!  ");
    lcd.setCursor(0, 1);
    lcd.print("Presione boton ");

    while (digitalRead(BOTON_PIN) == HIGH) {
      enviarDatosPeriodicamente();
      delay(100);
    }
    delay(200);
    esperarVaciado();
    return;
  }

  // Lleno por volumen (ultrasónico), confirmado durante 5 s
  if (distancia_cm <= DISTANCIA_MINIMA) {
    Serial.println("Objeto detectado. Verificando persistencia...");
    bool estaLleno = true;

    for (int i = 5; i >= 1; i--) {
      lcd.setCursor(0, 0);
      lcd.print("Verificando...  ");
      lcd.setCursor(0, 1);
      lcd.printf("Espere: %ds     ", i);

      for (int chequeo = 0; chequeo < 5; chequeo++) {
        enviarDatosPeriodicamente();
        delay(200);
        if (medirDistancia() > DISTANCIA_MINIMA) {
          estaLleno = false;
          break;
        }
      }
      if (!estaLleno) break;
    }

    if (estaLleno) {
      servoTapa.write(ANGULO_CERRADO);
      lcd.setCursor(0, 0);
      lcd.print("!TACHO LLENO!  ");
      lcd.setCursor(0, 1);
      lcd.print("Presione boton ");

      while (digitalRead(BOTON_PIN) == HIGH) {
        enviarDatosPeriodicamente();
        delay(100);
      }
      delay(200);
      esperarVaciado();
    }

  } else {
    // Modo disponible
    servoTapa.write(ANGULO_ABIERTO);

    lcd.setCursor(0, 0);
    lcd.print("Tacho DISPONIBLE");
    lcd.setCursor(0, 1);
    lcd.printf("P:%.2fkg D:%02dcm", peso_actual, distancia_cm);

    delay(300);
  }
}
