"""
Tacho inteligente con IA local: servidor en la Raspberry Pi 5
-------------------------------------------------------------
- POST /datos : recibe {"nivel": %, "peso": kg} del ESP32, calcula el estado
                (Lleno / Disponible / Vacío), le pone fecha y hora y lo guarda
                en base_datos.json (últimos 50 registros).
- GET  /      : página de chat para el usuario.
- POST /chat  : calcula los datos reales (estado, peso máximo, veces lleno)
                y se los pasa al modelo Qwen2 1.5B que corre en Ollama, para
                que responda en lenguaje natural.

Requisitos: Python 3, Flask, requests y Ollama con el modelo qwen2:1.5b
    pip install flask requests
    ollama pull qwen2:1.5b
Ejecutar:  python3 servidor.py   (queda en http://<IP_DE_LA_RASPBERRY>:5000)
"""

from flask import Flask, request, jsonify, render_template_string
import json
import requests
import os
from datetime import datetime

app = Flask(__name__)

# ---------------------------------------------------------
# 1. LA INTERFAZ GRÁFICA
# ---------------------------------------------------------
HTML_CHAT = """
<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Tacho Inteligente</title>
    <style>
        body { font-family: 'Segoe UI', sans-serif; background-color: #2c3e50; color: white; display: flex; flex-direction: column; align-items: center; padding: 20px; margin: 0;}
        #chatbox { width: 100%; max-width: 500px; height: 400px; background: #ecf0f1; border-radius: 10px; padding: 15px; overflow-y: auto; color: black; display: flex; flex-direction: column; gap: 10px;}
        .mensaje { padding: 10px; border-radius: 10px; max-width: 80%; }
        .yo { background: #3498db; color: white; align-self: flex-end; }
        .tacho { background: #2ecc71; color: white; align-self: flex-start; }
        .input-zone { margin-top: 15px; width: 100%; max-width: 530px; display: flex; gap: 10px; }
        input[type="text"] { flex-grow: 1; padding: 15px; border-radius: 25px; border: none; outline: none; font-size: 16px; }
        button { padding: 15px 20px; border-radius: 25px; border: none; background: #e74c3c; color: white; font-weight: bold; cursor: pointer; font-size: 16px; }

        .escribiendo:after {
            content: '.';
            animation: puntos 1.5s steps(5, end) infinite;
        }
        @keyframes puntos {
            0%, 20% { content: '.'; }
            40% { content: '..'; }
            60% { content: '...'; }
            80%, 100% { content: ''; }
        }
    </style>
</head>
<body>
    <h2>🤖 Mi Tacho Inteligente</h2>
    <div id="chatbox">
        <div class="mensaje tacho">¡Hola! Soy tu basurero interactivo. ¿En qué te ayudo?</div>
    </div>

    <div class="input-zone">
        <input type="text" id="mensaje" placeholder="Escribe tu mensaje aquí..." onkeypress="if(event.key === 'Enter') enviar()">
        <button onclick="enviar()">Enviar</button>
    </div>

    <script>
        function enviar() {
            var input = document.getElementById("mensaje");
            var texto = input.value;
            if (!texto) return;

            var chatbox = document.getElementById("chatbox");
            chatbox.innerHTML += '<div class="mensaje yo">' + texto + '</div>';
            input.value = "";
            chatbox.scrollTop = chatbox.scrollHeight;

            var idPensando = "pensando-" + Date.now();
            chatbox.innerHTML += '<div id="' + idPensando + '" class="mensaje tacho"><span class="escribiendo">Pensando</span></div>';
            chatbox.scrollTop = chatbox.scrollHeight;

            fetch("/chat", {
                method: "POST",
                headers: {"Content-Type": "application/json"},
                body: JSON.stringify({pregunta: texto})
            })
            .then(res => res.json())
            .then(data => {
                document.getElementById(idPensando).remove();
                chatbox.innerHTML += '<div class="mensaje tacho">' + data.respuesta + '</div>';
                chatbox.scrollTop = chatbox.scrollHeight;
            }).catch(e => {
                document.getElementById(idPensando).remove();
                chatbox.innerHTML += '<div class="mensaje tacho" style="background:red; color:white;">Error de conexión.</div>';
            });
        }
    </script>
</body>
</html>
"""

# ---------------------------------------------------------
# 2. LAS RUTAS DEL SERVIDOR
# ---------------------------------------------------------

@app.route('/')
def inicio():
    return render_template_string(HTML_CHAT)

@app.route('/datos', methods=['POST'])
def recibir_datos():
    nuevo_dato = request.json

    nivel = float(nuevo_dato.get('nivel', 0))
    peso = float(nuevo_dato.get('peso', 0.0))

    if peso >= 0.8 or nivel >= 95:
        estado_actual = "Lleno"
    elif peso <= 0.05 and nivel <= 5:
        estado_actual = "Vacío"
    else:
        estado_actual = "Disponible"

    nuevo_dato["estado"] = estado_actual
    nuevo_dato["fecha_hora"] = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

    print(f"\n[NUEVO REPORTE] -> Estado: {estado_actual} | Nivel: {nivel}% | Peso: {peso}kg")

    historial = []
    if os.path.exists('base_datos.json'):
        with open('base_datos.json', 'r') as archivo:
            try:
                historial = json.load(archivo)
            except json.JSONDecodeError:
                pass

    historial.append(nuevo_dato)
    if len(historial) > 50:
        historial = historial[-50:]

    with open('base_datos.json', 'w') as archivo:
        json.dump(historial, archivo)

    return jsonify({"estado": "ok", "total_registros": len(historial)}), 200

@app.route('/chat', methods=['POST'])
def chat_ia():
    pregunta_usuario = request.json.get("pregunta", "")

    datos_calculados = "Aún no hay datos."
    estado_actual = "Desconocido"
    veces_lleno = 0

    if os.path.exists('base_datos.json'):
        with open('base_datos.json', 'r') as archivo:
            try:
                historial = json.load(archivo)

                if len(historial) > 0:
                    estado_actual = historial[-1].get('estado', 'Desconocido')
                    dato_max_peso = max(historial, key=lambda x: float(x.get('peso', 0.0)))
                    peso_maximo = dato_max_peso.get('peso')
                    hora_maxima = dato_max_peso.get('fecha_hora')

                    estado_anterior = None
                    for dato in historial:
                        estado_bucle = dato.get('estado', '')
                        if estado_bucle == "Lleno" and estado_anterior != "Lleno":
                            veces_lleno += 1
                        estado_anterior = estado_bucle

                    datos_calculados = f"""
                    DATOS REALES:
                    - Estado actual: {estado_actual}
                    - Peso máximo registrado: {peso_maximo}kg a las {hora_maxima}
                    - Cantidad de veces que se llenó: {veces_lleno}
                    """
            except Exception:
                pass

    prompt = f"""Eres el asistente inteligente de un tacho de basura IoT.
    Aquí tienes el resumen matemático del sistema: {datos_calculados}

    REGLAS DE RESPUESTA:
    1. Responde de forma natural, fluida y profesional. Evita las comillas, las frases robóticas y no menciones que estás leyendo datos matemáticos.
    2. Si preguntan por el estado, di: "Hola, actualmente el tacho se encuentra en estado {estado_actual}."
    3. Si preguntan cuántas veces se llenó, di: "Hoy el tacho ha llegado a su capacidad máxima en {veces_lleno} ocasiones."
    4. Si preguntan por el peso máximo, usa el dato de peso máximo.

    Pregunta del usuario: '{pregunta_usuario}'"""

    url_ollama = "http://127.0.0.1:11434/api/generate"
    payload = {"model": "qwen2:1.5b", "prompt": prompt, "stream": False}

    try:
        respuesta_ollama = requests.post(url_ollama, json=payload).json()
        respuesta_texto = respuesta_ollama.get("response", "Error procesando el texto.")
    except Exception as e:
        respuesta_texto = "Error de conexión con el modelo local."

    return jsonify({"respuesta": respuesta_texto})

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000)
