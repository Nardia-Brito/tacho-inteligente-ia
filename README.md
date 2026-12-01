<p align="center">
  <img src="media/banner.png" alt="Tacho inteligente con IA local: ESP32, Raspberry Pi 5, LLM local Qwen2, Flask, IoT" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/ESP32-5C0A1E?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/Raspberry_Pi_5-7A1429?style=for-the-badge&logo=raspberrypi&logoColor=white" alt="Raspberry Pi 5">
  <img src="https://img.shields.io/badge/Python-8A1C32?style=for-the-badge&logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/Flask-7A1429?style=for-the-badge&logo=flask&logoColor=white" alt="Flask">
  <img src="https://img.shields.io/badge/Ollama_%C2%B7_Qwen2-5C0A1E?style=for-the-badge&logo=ollama&logoColor=white" alt="Ollama y Qwen2">
  <img src="https://img.shields.io/badge/C++-7A1429?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++">
</p>

<p align="center">
  Basurero universitario con sensores de <b>peso y nivel</b> que cierra su tapa cuando se llena,<br>
  envía sus datos por Wi-Fi a una <b>Raspberry Pi 5</b> y responde preguntas en <b>lenguaje natural</b><br>
  con un modelo de IA que corre <b>localmente</b>, sin servicios en la nube.
</p>

<p align="center">
  <sub>Programación de Sistemas Telemáticos · ESPOL · PAO 1 2026 · realizado en 4.º semestre de Ingeniería Mecatrónica</sub>
</p>

<br>

<p align="center">
  <img src="media/tacho_electronica.jpg" height="420" alt="Tacho con la caja de electrónica montada al costado">
  &nbsp;
  <img src="media/chat_estado.jpg" height="420" alt="Chat web: el tacho responde cuántas veces se llenó y su estado actual">
</p>

<img src="media/divisor.png" width="100%" alt="">

## La idea

Un tacho normal solo avisa que está lleno cuando ya se desborda. Y aunque un sistema IoT guarde datos, para consultarlos normalmente hay que saber programar o leer tablas.

Este proyecto propone algo distinto: **preguntarle al tacho como a una persona**. Por ejemplo: *"¿Cuántas veces se llenó hoy?"*, *"¿A qué hora se registró el mayor peso?"* o *"¿En qué estado está ahora?"*. Un modelo de lenguaje que corre en la propia Raspberry Pi responde con los datos reales del sensor.

<br>

<img src="media/caracteristicas.png" width="100%" alt="Preguntas en español, IA local, doble sensor y tapa automática">

<img src="media/divisor.png" width="100%" alt="">

## Arquitectura

```mermaid
%%{init: {'theme':'base','themeVariables':{'primaryColor':'#5C0A1E','primaryTextColor':'#FBF1F3','primaryBorderColor':'#8A1C32','lineColor':'#8A1C32','secondaryColor':'#7A1429','tertiaryColor':'#F3DCE1','clusterBkg':'#FBF1F3','clusterBorder':'#8A1C32','fontFamily':'Inter, Segoe UI, Arial'}}}%%
flowchart LR
    subgraph T["Tacho"]
        S1["Celda de carga + HX711"] --> E["ESP32"]
        S2["Ultrasónico HC-SR04"] --> E
        E --> SV["Servo de la tapa"]
        E --> L["LCD 16x2"]
        B["Botón de vaciado"] --> E
    end
    subgraph R["Raspberry Pi 5"]
        F["Servidor Flask"] --> DB[("base_datos.json")]
        F --> O["Ollama · Qwen2 1.5B"]
    end
    E -- "HTTP POST /datos cada 10 s" --> F
    U["Celular o PC"] -- "Pregunta en el chat web" --> F
    F -- "Respuesta en lenguaje natural" --> U
```

**Por qué funciona bien con un modelo pequeño:** el modelo no hace cuentas. El servidor en Python calcula los datos exactos (estado actual, peso máximo y su hora, cuántas veces se llenó) y se los entrega al modelo ya resueltos. El modelo solo los convierte en una respuesta natural. Así se evitan respuestas inventadas, aunque el modelo tenga apenas 1.5 mil millones de parámetros.

<img src="media/divisor.png" width="100%" alt="">

## Cómo funciona el tacho

| Estado | Condición | Qué hace |
|---|---|---|
| **Disponible** | Peso y nivel por debajo del límite | Tapa abierta, LCD muestra peso y distancia |
| **Lleno por peso** | Peso ≥ 0.8 kg | Cierra la tapa y pide presionar el botón |
| **Lleno por volumen** | Objeto a ≤ 10 cm durante 5 s seguidos | Cierra la tapa y pide presionar el botón |
| **Vaciado** | Se presionó el botón | Abre la tapa, espera que retiren la bolsa y vuelve a tarar la balanza |

El ESP32 sigue enviando datos a la Raspberry Pi **incluso mientras espera el botón o el vaciado**, para que el historial no tenga huecos.

El servidor clasifica cada reporte como *Lleno*, *Disponible* o *Vacío*, le pone fecha y hora y guarda los últimos 50 registros.

<p align="center">
  <img src="media/chat_respuestas.jpg" width="560" alt="El tacho responde el mayor peso registrado y su estado actual">
</p>

<img src="media/divisor.png" width="100%" alt="">

## Hardware

<table>
<tr>
<td width="55%" valign="top">

| Componente | Uso |
|---|---|
| ESP32 | Lee sensores, controla la tapa, envía datos |
| Raspberry Pi 5 | Servidor, base de datos e IA |
| Celda de carga + HX711 | Peso de la basura |
| Ultrasónico HC-SR04 | Nivel de llenado |
| Servomotor | Tapa automática |
| LCD 16×2 con I2C | Estado en el tacho |
| Botón | Confirmar vaciado |
| Fuente AC/DC de 5 V | Alimentación de actuadores |

Conexiones pin por pin: **[docs/conexiones.md](docs/conexiones.md)**
Simulación del circuito: **[Wokwi](https://wokwi.com/projects/471302390989787137)**

</td>
<td width="45%" valign="top">

<img src="media/tacho_cerrado.jpg" alt="Tacho cerrado con su etiqueta de proyecto" width="100%">

</td>
</tr>
</table>

### Presupuesto de compras del equipo

| Ítem | Costo |
|---|---|
| Pantalla LCD | $7.00 |
| Módulo (sensor de peso) | $5.50 |
| Placa adaptadora para Raspberry Pi | $4.25 |
| Adaptador USB a microSD | $3.20 |
| Servomotor | $3.00 |
| Protoboard | $3.00 |
| Mobile host | $3.00 |
| Sensor ultrasónico | $2.55 |
| Cable micro-USB / USB-C | $2.50 |
| **Total** | **$34.00** (≈ $6.80 por integrante) |

<sub>El ESP32 y la Raspberry Pi 5 no entran en este total.</sub>

<img src="media/divisor.png" width="100%" alt="">

## Software

| Capa | Tecnología | Archivo |
|---|---|---|
| Firmware | C++ en Arduino IDE (ESP32Servo, HX711, LiquidCrystal I2C, HTTPClient) | [tacho_inteligente.ino](esp32/tacho_inteligente/tacho_inteligente.ino) |
| Servidor | Python 3 + Flask, API REST con JSON | [servidor.py](raspberry/servidor.py) |
| Base de datos | Archivo JSON con los últimos 50 registros | `base_datos.json` (se crea solo) |
| IA | Ollama con el modelo Qwen2 1.5B, ejecución local | dentro de `servidor.py` |
| Sistema operativo | Raspberry Pi OS (Linux basado en Debian), acceso por SSH y VNC | |

<p align="center">
  <img src="media/servidor_terminal.jpg" width="640" alt="Terminal de la Raspberry Pi recibiendo los POST del ESP32 cada 10 segundos">
  <br><sub>La Raspberry Pi recibiendo los reportes del ESP32 cada 10 segundos.</sub>
</p>

<img src="media/divisor.png" width="100%" alt="">

## Cómo ponerlo en marcha

**Raspberry Pi 5**

```bash
# 1. Instalar Ollama y descargar el modelo
curl -fsSL https://ollama.com/install.sh | sh
ollama pull qwen2:1.5b

# 2. Instalar dependencias y correr el servidor
pip install -r raspberry/requirements.txt
python3 raspberry/servidor.py
```

**ESP32**

1. Abre [`tacho_inteligente.ino`](esp32/tacho_inteligente/tacho_inteligente.ino) en Arduino IDE con el paquete de placas ESP32.
2. Escribe tu red Wi-Fi, tu contraseña y la IP de la Raspberry Pi en las primeras líneas.
3. Súbelo. El ESP32 y la Raspberry Pi deben estar en la **misma red**.

**Usar el chat:** desde un celular o una PC conectados a esa red, abre `http://IP_DE_LA_RASPBERRY:5000`.

<img src="media/divisor.png" width="100%" alt="">

## Problemas que resolvimos

| Problema | Solución |
|---|---|
| Llama 3 respondía demasiado lento en la Raspberry Pi | Cambiar a **Qwen2 1.5B**, más liviano y suficientemente rápido |
| El modelo se equivocaba con horas y pesos | Calcular los datos en Python y dárselos al modelo ya resueltos |
| Dejaban de llegar datos cuando el tacho estaba lleno | El ESP32 quedaba atrapado esperando el botón; se agregó el envío periódico dentro de cada espera |
| La Raspberry Pi no aparecía en la red | Hotspot con nombre sin espacios ni caracteres especiales, y búsqueda de la IP por la dirección MAC |
| Configurar la Raspberry Pi sin monitor | Wi-Fi y SSH configurados desde Raspberry Pi Imager, y escritorio remoto por VNC desde el celular |
| Al cambiar de red cambia la IP de la Raspberry | Revisarla con `hostname -I` y actualizarla en el ESP32 |
| Elegir protocolo de comunicación | Se comparó MQTT con HTTP y se eligió HTTP por simplicidad para el prototipo |

<img src="media/divisor.png" width="100%" alt="">

## Próximos pasos

- Pasar de HTTP a **MQTT** para escalar a muchos tachos del campus.
- Usar una base de datos real (**SQLite**) para guardar el historial completo, no solo 50 registros.
- Ejecutar el servidor como **servicio del sistema** para que arranque solo al encender la Raspberry Pi.
- Mostrar un mapa de todos los tachos de la universidad con su estado en tiempo real.

<img src="media/divisor.png" width="100%" alt="">

## Lo que aprendí

- Diseñar un sistema **IoT de extremo a extremo**: sensores, microcontrolador, red, servidor, base de datos e interfaz.
- Crear una **API REST con Flask** y comunicarla con un ESP32 por HTTP y JSON.
- Ejecutar un **modelo de lenguaje local** en hardware limitado y decidir qué modelo usar según la velocidad.
- Usar **ingeniería de prompts** y precálculo de datos para que una IA pequeña responda con precisión.
- Administrar una **Raspberry Pi por SSH y VNC** en Linux.
- Calibrar una **celda de carga** con HX711.

<img src="media/divisor.png" width="100%" alt="">

<p align="center">
  <b>Nardia Brito</b><br>
  <sub>Estudiante de Ingeniería Mecatrónica · ESPOL</sub><br>
  <sub>Proyecto en equipo · Programación de Sistemas Telemáticos</sub>
</p>
