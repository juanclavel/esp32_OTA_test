# Juegos en familia (ESP32)

El ESP32 se conecta al WiFi de casa y sirve una página web con juegos.
Cada jugador entra desde el navegador de su móvil, en la misma red:
**http://familia.local** (o la IP que aparece en el monitor serie a 115200 baudios).

## Juegos

- **Apodos:** aparece el apodo de un familiar y el primero que escribe su nombre
  completo gana un punto. No importan las mayúsculas ni los acentos. Si nadie
  acierta en 30 segundos se muestra la respuesta y pasa a otro familiar.
- **Reflejos:** el botón se pone verde en un momento al azar y gana el que lo toque
  más rápido. Tocar antes de tiempo te deja fuera de esa ronda. El LED de la placa
  se enciende mientras está en verde.

La tabla de puntos es común a todos. Cualquier jugador puede cambiar de juego o
poner los puntos a cero.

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
