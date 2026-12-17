# Juegos en familia (ESP32)

El ESP32 se conecta al WiFi de casa y sirve una página web con juegos.
Cada jugador entra desde el navegador de su móvil, en la misma red:
**http://familia.local** (o la IP que aparece en el monitor serie a 115200 baudios).

## Juegos

Con puntos (todos a la vez, cada uno desde su móvil):

- **Apodos:** aparece el apodo de un familiar y el primero que escribe su nombre
  completo gana un punto. No importan las mayúsculas ni los acentos. Si nadie
  acierta en 30 segundos se muestra la respuesta y pasa a otro familiar.
- **Reflejos:** el botón se pone verde en un momento al azar y gana el que lo toque
  más rápido. Tocar antes de tiempo te deja fuera de esa ronda. El LED de la placa
  se enciende mientras está en verde.
- **Morse:** el LED de la placa (y una luz en la pantalla) parpadea una letra en
  código Morse. El primero que escribe la letra gana. Hay chuleta, sonido y pista.
- **Adivina el número:** del 1 al 100. Todos ven las pistas de los demás
  («es mayor», «es menor») y el que acierta gana.
- **Tres en raya:** los dos primeros que se sientan juegan y el resto mira.
- **Preguntas:** cultura general con cuatro opciones. Cada acierto vale un punto.
  Las preguntas están en `trivia_questions.h` y puedes añadir las tuyas.
- **Adivina la melodía:** cada móvil toca una canción popular y hay que elegir el
  título. Quien falla queda fuera de esa ronda. Las melodías están en `melodies.h`.

Récords (cada uno juega en su móvil):

- **Simón:** repite la secuencia de colores, que se alarga en cada ronda.
- **Esquivar:** mueve el cuadrado con el dedo y esquiva lo que cae.

La placa guarda en su memoria los mejores récords (también el de Reflejos), así que
siguen ahí aunque se apague. La tabla de puntos es común a todos y se borra al
reiniciar. Cualquier jugador puede cambiar de juego (cambia para todos) o poner los
puntos a cero.

## Antes de compilar

Hacen falta dos archivos locales. Están en `.gitignore`, así que no se suben al repositorio.

1. **Credenciales WiFi:**

   ```bash
   cp secrets.example.h secrets.h
   ```

   Edita `secrets.h` y pon el nombre (`WIFI_SSID`) y la contraseña (`WIFI_PASS`) de tu red.

2. **Familiares para el juego de apodos:**

   ```bash
   cp family.example.h family.h
   ```

   Edita `family.h` y escribe cada apodo con su nombre completo.

Después compila y sube el sketch con el IDE de Arduino (placa ESP32 Dev Module) o con `arduino-cli`.
