# Challenge Arena · Pregunta Rápida (2 botones)

Juego de preguntas con dos botones físicos: el presentador lee la pregunta, abre
los botones y **el primero que pulsa responde**. Si acierta gana puntos; si falla,
el otro equipo puede pulsar para responder (rebote).

```
challenge_arena/
├── buzzer_esp32s3/buzzer_esp32s3.ino   firmware del ESP32-S3 (los 2 botones)
└── web/pregunta_rapida.html            pantalla del juego (se proyecta)
```

El **ESP32 decide quién pulsó primero** con interrupciones y `micros()`. Así el
retraso del USB o de la computadora no influye: el resultado es justo aunque
los dos equipos pulsen con milisegundos de diferencia. La pantalla incluso
muestra por cuánto ganó («Ganó por 4.2 ms»).

## Materiales

| Cantidad | Pieza |
|---|---|
| 1 | ESP32-S3 (DevKitC-1 o similar) y cable USB de datos |
| 2 | Pulsadores grandes (tipo arcade o de hongo), normalmente abiertos |
| 2 | LEDs (rojo y azul) + 2 resistencias de 220 Ω |
| 1 | Zumbador **pasivo** (opcional) |
| — | Cable para llevar cada botón a su equipo (1–3 m) |

## Conexión

```
            ESP32-S3
          ┌──────────┐
 Botón 1 ─┤ GPIO 4   │      Cada botón: un terminal al GPIO y el otro a GND.
 Botón 2 ─┤ GPIO 5   │      (Se usa la resistencia pull-up interna.)
          │          │
  LED 1  ─┤ GPIO 6   ├─ 220 Ω ─ LED rojo ─ GND
  LED 2  ─┤ GPIO 7   ├─ 220 Ω ─ LED azul ─ GND
 Zumbador─┤ GPIO 15  │      (+ del zumbador al GPIO, – a GND)
          │      GND ├─ común para botones, LEDs y zumbador
          └──────────┘
```

* Si los cables de los botones miden más de 1 m, pon una resistencia de **10 kΩ
  entre cada GPIO de botón y 3V3** y, si hay ruido, un capacitor de 100 nF entre
  el GPIO y GND.
* Si tus botones arcade traen LED interno de 12 V, no lo conectes directo al
  ESP32: usa los LEDs aparte o un transistor.
* Los pines se cambian al inicio del `.ino` (`BTN_PIN`, `LED_PIN`, `BUZZER_PIN`).
  Evita GPIO 0, 3, 45, 46 (arranque) y 19/20 (USB).

## Cargar el firmware (Arduino IDE)

1. Instala el soporte para ESP32 (Gestor de tarjetas → «esp32» de Espressif).
2. Abre `buzzer_esp32s3/buzzer_esp32s3.ino`.
3. Placa: **ESP32S3 Dev Module**.
   * Si conectas por el puerto USB **nativo** (el que dice «USB»): activa
     *Herramientas → USB CDC On Boot → Enabled*.
   * Si usas el puerto «UART/COM», déjalo como está.
4. Sube el programa. Al encender, los LEDs parpadean dos veces.

**Prueba sin computadora:** si a los 5 s nadie se conecta, la placa entra en
*modo prueba*: pulsa un botón, se enciende su LED 3 s y se vuelve a abrir. En el
Monitor Serie (115200) verás `WIN 1`, `WIN 2`, etc.

## Jugar

1. Abre `web/pregunta_rapida.html` en **Google Chrome o Microsoft Edge**
   (la conexión USB desde el navegador solo funciona en ellos). Puedes abrir el
   archivo con doble clic; no hace falta internet.
2. Pulsa **🔌 Conectar botones** y elige el puerto del ESP32.
3. (Opcional) **📽️ Ventana proyector** abre una segunda ventana sin controles y
   sin respuestas: arrástrala al proyector (pantalla extendida) y ponla en
   pantalla completa. En tu pantalla verás la respuesta como ayuda.
4. Escribe los nombres de los equipos haciendo clic sobre ellos.
5. **📝 Preguntas**: pega tus preguntas, una por línea:
   `¿Pregunta? | Respuesta | puntos` (los puntos son opcionales).

| Tecla | Acción |
|---|---|
| **Espacio** | Abrir botones (cuando terminas de leer la pregunta) |
| **C** | Respuesta correcta → suma puntos |
| **X** | Respuesta incorrecta → rebote al otro equipo (o se revela) |
| **R** | Mostrar la respuesta |
| **N** / → | Siguiente pregunta (en la última muestra al ganador) |
| **B** / ← | Pregunta anterior |
| **Z** | Deshacer los últimos puntos |
| **F** | Pantalla final con el ganador |
| **A** / **L** | Simulan el botón 1 y el 2 (solo sin la placa conectada) |

### Reglas que puedes ajustar (⚙️ Ajustes)

* Puntos por acierto (10) y puntos que se restan por fallo (0).
* Segundos para responder después de pulsar (10) y para pulsar (sin límite).
* **Rebote**: si un equipo falla, el otro puede pulsar para responder.
* **Castigar la anticipación**: quien pulsa antes de que abras los botones
  queda fuera de esa pregunta.
* Barajar preguntas y activar o desactivar los sonidos.

El marcador, los nombres, las preguntas y los ajustes se guardan en el navegador.

## Protocolo serie (115200 baudios, una línea por mensaje)

| Dirección | Mensaje | Significado |
|---|---|---|
| PC → ESP32 | `ARM` / `ARM 1` / `ARM 2` | Abrir ambos botones / solo el 1 / solo el 2 |
| PC → ESP32 | `RESET` | Cerrar botones y apagar LEDs |
| PC → ESP32 | `PING`, `STATE`, `HELLO` | Diagnóstico |
| ESP32 → PC | `WIN n` | El botón *n* pulsó primero |
| ESP32 → PC | `LATE n us` | El otro botón llegó *us* microsegundos después |
| ESP32 → PC | `EARLY n` | Botón *n* pulsado con los botones cerrados |
| ESP32 → PC | `STATE IDLE` / `STATE ARMED m` / `STATE LOCKED` | Estado actual |

LEDs: parpadeo lento = botón abierto; parpadeo rápido y luego fijo = ese equipo
ganó el turno; apagado = cerrado.
