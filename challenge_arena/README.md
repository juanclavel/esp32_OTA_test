# Challenge Arena · Botones para la fiesta familiar

Hasta **4 botones físicos** (entradas A1–A4 de la placa **KinCony S3**) y una
página web que se proyecta. En el menú se eligen los juegos que se van a jugar:

| Reto | Juego | Cómo se gana |
|---|---|---|
| 11 | **Pregunta Rápida** | El primero que pulsa responde; si acierta suma puntos, si falla rebota a los demás |
| 21 | **¿Qué es?** | Aparece un objeto (animal, carro, fruta…) borroso y de cerca que se va aclarando; el primero que pulse dice su nombre. Mientras antes, más puntos |
| 22 | **Cálculo rápido** | Aparece una operación (por ejemplo `7 × 8 = ?`); el primero que pulse da el resultado |
| 02 | **10 segundos exactos** | Pulsar para arrancar y otra vez para detener lo más cerca de 10.000 s |
| 03 | **Memoria de tiempo** | Igual, pero el contador se oculta a los 3 s |
| 04 | **Tiempo aleatorio** | Cada ronda tiene un objetivo distinto (3.000 a 15.000 s) |
| 05 | **Reflejos** | Pulsar cuando la pantalla se pone verde; anticiparse anula el intento |

Hay un **marcador general** entre juegos. En Pregunta Rápida cada acierto suma
3 puntos (configurable); en los retos de tiempo y en Reflejos el 1.º, 2.º y 3.º
de cada ronda reciben 3, 2 y 1 puntos, como propone la guía. Al final aparece el podio.

```
challenge_arena/
├── buzzer_esp32s3/buzzer_esp32s3.ino   firmware (botones, Ethernet, servidor web)
├── buzzer_esp32s3/page_gz.h            la página comprimida dentro del firmware (generado)
├── buzzer_esp32s3/kincony_s3_pins.h     mapa completo de pines de la KinCony S3 (todos los GPIO)
├── web/challenge_arena.html            la aplicación del juego
├── launcher/ChallengeArena.exe         lanzador para Windows (doble clic y a jugar)
├── launcher/*.go                       código del lanzador
├── tools/embed_page.py                 genera page_gz.h a partir de la página
└── tools/build_launcher.sh             compila ChallengeArena.exe
```

**La placa mide todos los tiempos.** Decide quién pulsó primero y mide los
cronómetros y las reacciones con su propio reloj. El retraso de la red, de la
computadora o del proyector no cambia los resultados.

## Conexión de los botones

```
 Bornera superior de la KinCony S3:   3V3  W2  W1  GND  A4  A3  A2  A1
                                       │                 │   │   │   │
                                       ├── Botón 4 ──────┘   │   │   │
                                       ├── Botón 3 ──────────┘   │   │
                                       ├── Botón 2 ──────────────┘   │
                                       └── Botón 1 ──────────────────┘
```

* Cada botón (normalmente abierto) va **entre 3V3 y su entrada A**. Un terminal
  de cada botón se une al borne 3V3 y el otro va a A1, A2, A3 o A4.
* Pon los **puentes (jumpers) de A1–A4 en modo voltaje** (0‑5 V), no en 4‑20 mA.
* Las entradas se leen con el ADC cada 0,5 ms (resolución de medio milisegundo)
  y se **calibran al encender**: no pulses ningún botón en los primeros 2 segundos.
* Para comprobarlas, escribe `RAW` en el Monitor Serie: verás `lectura/reposo`
  de cada entrada. Al pulsar, la lectura debe subir más de 600. Si no sube lo
  suficiente, baja `PRESS_DELTA` en el `.ino`.

**Opcional, en el conector P1 (GPIO libres):** LEDs de los jugadores 1–4 en
GPIO10, 11, 12 y 13 (cada uno con una resistencia de 220 Ω a GND) y un zumbador
pasivo en GPIO14. Si no los usas, no pasa nada.

## Cargar el firmware (Arduino IDE)

1. Gestor de tarjetas: instala **esp32 de Espressif, versión 3.x**.
2. Gestor de bibliotecas: instala **Async TCP** y **ESP Async WebServer**
   (ambas de *ESP32Async*).
3. Abre `buzzer_esp32s3/buzzer_esp32s3.ino` y elige:
   * Placa: **ESP32S3 Dev Module**
   * **USB CDC On Boot: Enabled** (obligatorio: el puerto serie normal, GPIO43/44,
     lo usa el chip de red W5500)
   * Flash Size según tu módulo (4 MB o más); el esquema de particiones por defecto sirve.
4. Conecta la placa por USB‑C y sube el programa. Si no entra en modo de carga,
   mantén **Download**, pulsa **Reset** y suelta Download.
5. Conecta el cable de red al router. En el Monitor Serie (115200) aparecerá:
   `INFO red lista: abre http://192.168.x.x/  o  http://arena.local/`

> Si cambias `web/challenge_arena.html`, ejecuta `python3 tools/embed_page.py`
> antes de volver a compilar, para actualizar la página que lleva la placa.

La red usa DHCP. Para una IP fija, pon `USE_STATIC_IP 1` y ajusta las
direcciones al inicio del `.ino`.

## Iniciar con ChallengeArena.exe (Windows)

La forma más fácil en Windows 10/11: **doble clic en `launcher/ChallengeArena.exe`**.

- Busca la placa sola en la red (primero `arena.local` y luego toda la red local)
  y la página se conecta en cuanto la encuentra. Si la placa se reinicia o cambia
  de IP, la vuelve a buscar.
- Abre el **control** en una ventana tipo aplicación (Chrome o Edge).
- Si hay **dos pantallas** (Windows en modo «Extender», Win+P), abre el
  **proyector a pantalla completa en la segunda pantalla**, sin arrastrar nada.
  Con una sola pantalla, usa el botón 📽️ Proyector de la aplicación.
- La aplicación va dentro del .exe y se abre siempre en `http://127.0.0.1:8765/`,
  así preguntas, objetos, fotos y marcador se guardan aunque cambie la IP de la placa.
- **Deja abierta la ventana negra** mientras juegas; ciérrala para terminar.
- Sin placa también funciona: teclas 1–4, o botón **Conectar** → USB.

Opciones (crea un acceso directo y agrégalas al final de «Destino»):
`-ip 192.168.1.50` usa esa IP sin buscar · `-sinproyector` no abre la ventana del proyector.

La primera vez Windows puede mostrar «Windows protegió su PC» porque el programa
no está firmado: **Más información → Ejecutar de todas formas**.

Si cambias `web/challenge_arena.html`, vuelve a compilar el .exe con
`tools/build_launcher.sh` (necesita Go) además de `tools/embed_page.py`.

## Jugar

1. En una computadora conectada a la **misma red**, abre **http://arena.local/**
   (o la IP que mostró el Monitor Serie). La página **se conecta sola** a los
   botones; arriba a la derecha dice «Botones conectados · red». Funciona en
   cualquier navegador, también en tablet o celular.
2. Conecta la computadora al proyector. Con **📽️ Proyector** se abre una segunda
   ventana sin controles ni respuestas: arrástrala al proyector y ponla en
   pantalla completa (⛶). Tú ves la respuesta en tu pantalla.
3. En el **Menú**: elige cuántos jugadores hay (2, 3 o 4), escribe los nombres y
   **toca los juegos que quieres jugar**. Después pulsa **Empezar**.
4. Pasa al siguiente juego con **Siguiente juego ▸** (tecla G) o con las pestañas.

También puedes abrir `web/challenge_arena.html` desde tu computadora y usar
**🔌 Conectar**, ya sea por red (escribe la IP) o por cable USB (solo Chrome o Edge).
**Sin placa** se juega con las teclas **1, 2, 3 y 4**.

### Para el proyector

* Usa **📽️ Proyector**: abre una ventana con un **lienzo 16:9** que se adapta a
  cualquier resolución (720p, 1080p, 4K). Todo es texto y vectores, así que se ve
  nítido; las letras crecen con la pantalla.
* Pon el proyector en su **resolución nativa** y, en Windows, la pantalla en modo
  **Extender** (tecla Windows + P). Arrastra la ventana al proyector y pulsa ⛶.
* Animaciones: entrada de cada juego al estilo de concurso de TV, destello a
  pantalla completa con el nombre del equipo que pulsó primero, aro de cuenta
  regresiva, preguntas que aparecen palabra por palabra, marcador que cuenta
  subiendo con 👑 para el líder, confeti en aciertos y ganadores, y podio final con
  barras que suben. El fondo cambia de color según el momento del juego.
* Si la computadora tiene activado «reducir movimiento», las animaciones se apagan.

### Teclas del presentador

| Tecla | Pregunta Rápida | Retos de tiempo | Reflejos |
|---|---|---|---|
| **Espacio** | Abrir botones | Preparar ronda | Empezar / siguiente intento |
| **C** / **X** | Correcto / Incorrecto | | |
| **R** | Mostrar respuesta | | |
| **N** / **B** | Siguiente / anterior pregunta | | |
| **Esc** | | Cancelar ronda | Cancelar intento |
| **Z** | Deshacer el último reparto de puntos | ← | ← |
| **G** | Siguiente juego (en el último: podio) | ← | ← |
| **M** | Volver al menú | ← | ← |

### Cómo se juega cada reto

* **¿Qué es?:** pulsa Espacio y el objeto empieza a revelarse: borroso y muy de
  cerca al principio, cada vez más claro. Cuando alguien pulsa, la imagen se
  congela. Si acierta gana los puntos más un **bono por rapidez**: +2 si pulsó
  antes de la mitad (zona verde de la barra), +1 antes del 80 % (zona amarilla).
  Trae unos 100 objetos con emojis en 7 categorías (animales, vehículos, frutas y
  comida, casa, deportes, instrumentos, naturaleza). En **🖼️ Objetos** eliges qué
  categorías se juegan, agregas objetos (`emoji | nombre` o `https://imagen… | nombre`)
  y **subes tus propias fotos** con el nombre que hay que adivinar.
* **Cálculo rápido:** las operaciones se generan solas y no se acaban. La
  respuesta correcta aparece al revelar. Nivel en ⚙️ Ajustes: Fácil (sumas y restas
  hasta 20), Medio (hasta 100 y tablas), Difícil (tablas hasta el 12, divisiones
  exactas y operaciones combinadas como `5 + 3 × 4`) o Mixto.

* **Pregunta Rápida:** lee la pregunta y pulsa Espacio. El primero en pulsar
  responde con su tiempo para contestar. Quien pulsa antes de abrir queda fuera
  de esa pregunta (se puede desactivar). Las preguntas se editan en 📝.
* **10 segundos / Memoria / Aleatorio:** pulsa Espacio y los LEDs parpadean.
  Cada jugador pulsa **una vez para arrancar** su cronómetro (el LED queda fijo)
  y **otra vez para detenerlo**. Se muestra el error en ms y el premio de la guía:
  0 ms gran premio, 1–10 premio mayor, 11–50 secundario, 51–100 consolación.
* **Reflejos:** pulsa Espacio y la pantalla se pone **roja**. Tras 2 a 6 s se
  pone **verde** y se encienden los LEDs: pulsa lo más rápido posible. Si alguien
  pulsa en rojo, su intento es nulo. Gana el mejor tiempo válido de 3 intentos.
  Los LEDs se encienden en el instante exacto que se mide; la pantalla puede
  ponerse verde unos milisegundos después (igual para todos).

En ⚙️ **Ajustes** se cambian los puntos, los tiempos, el objetivo, los segundos
de «Memoria», los intentos y la espera de Reflejos. Todo (marcador, nombres,
preguntas, récords) se guarda en el navegador.

## Protocolo (WebSocket `ws://<IP>/ws` o USB serie 115200, una línea por mensaje)

`<m>` es una máscara de jugadores: 1 = J1, 2 = J2, 4 = J3, 8 = J4 (se suman; 15 = todos).

| Dirección | Mensaje | Significado |
|---|---|---|
| App → placa | `ARM [m]` | Pregunta Rápida: abrir los botones |
| App → placa | `TIMER [m]` | Retos de tiempo: 1.ª pulsación arranca, 2.ª detiene |
| App → placa | `REFLEX <min> <max> [m]` | Reflejos: espera aleatoria (ms) y luego GO |
| App → placa | `RESET` | Cerrar todo |
| App → placa | `PING`, `STATE`, `HELLO`, `RAW`, `CAL` | Diagnóstico y recalibración |
| Placa → app | `WIN n` / `LATE n us` / `EARLY n` | Primero en pulsar / llegó después / se anticipó |
| Placa → app | `TSTART n` / `TSTOP n us` | Arrancó / detuvo con el tiempo medido |
| Placa → app | `GO` / `REACT n us` / `FALSE n` | Verde / tiempo de reacción / anticipado |
