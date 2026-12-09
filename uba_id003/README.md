# ESP32 ↔ JCM UBA-10 (protocolo ID-003)

La ESP32 actúa como host del validador: lo sondea, lo configura, acepta billetes y da crédito.

## Cableado

| ESP32            | Adaptador | UBA-10 |
|------------------|-----------|--------|
| GPIO17 (TX2)     | →         | RXD    |
| GPIO16 (RX2)     | ←         | TXD    |
| GND              | —         | GND    |

**No conectes el UBA directamente a la ESP32** (3,3 V). Según el arnés/interfaz del UBA:
- **RS-232** → módulo MAX3232.
- **TTL 5 V / optoacoplador** → adaptador de niveles 5 V ↔ 3,3 V.

Consulta el pinout del conector de interfaz en el manual del UBA o en la máquina. El UBA va alimentado aparte (normalmente 12 V).

## Puerto serie
9600 baudios, **8E1** (paridad par).

## Uso
Abre el monitor serie a 115200 y escribe:

| Comando  | Acción |
|----------|--------|
| `on`     | habilitar aceptación |
| `off`    | inhibir |
| `reset`  | reset del UBA |
| `ver`    | versión y moneda del UBA |
| `auto`   | aceptar todos los billetes en escrow (por defecto) |
| `manual` | en escrow: `s` = aceptar, `r` = devolver |

## Denominaciones
En ESCROW el UBA envía un código `0x61`–`0x68`. Su valor depende de la moneda configurada en el UBA (`ver`). Rellena `DENOM_VALUE` en `uba_id003.ino`.

## Flujo
```
POWER UP → RESET → INITIALIZE → ajustes (C0..C5, C3=0) → IDLING
IDLING → ACCEPTING → ESCROW(código) → STACK-1 → STACKING → VEND VALID → ACK (crédito) → STACKED → IDLING
```
