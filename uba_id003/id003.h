// id003.h - Tramas del protocolo JCM ID-003 (UBA-10 y otros validadores JCM)
//
// Trama:  FC | LNG | CMD | DATOS... | CRC_L | CRC_H
//   LNG = longitud total de la trama (incluye FC, LNG, CMD, DATOS y CRC)
//   CRC = CRC-16/KERMIT (poli 0x1021 reflejado = 0x8408, init 0x0000)
//         calculado sobre FC..DATOS, se envía el byte bajo primero.
//
// Este archivo no depende de Arduino para poder probarlo en el PC.
#pragma once
#include <stdint.h>
#include <stddef.h>

namespace id003 {

const uint8_t SYNC = 0xFC;
const size_t MAX_FRAME = 64;

// ---- Comandos del host ----
enum Cmd : uint8_t {
  CMD_STATUS_REQ   = 0x11,
  CMD_RESET        = 0x40,
  CMD_STACK1       = 0x41,
  CMD_STACK2       = 0x42,
  CMD_RETURN       = 0x43,
  CMD_HOLD         = 0x44,
  CMD_WAIT         = 0x45,
  CMD_ACK          = 0x50,
  // Ajustes (el UBA responde repitiendo el mismo comando y datos)
  CMD_SET_DENOM    = 0xC0,  // 2 bytes: bit a 1 = denominación deshabilitada
  CMD_SET_SECURITY = 0xC1,  // 2 bytes
  CMD_SET_COMM     = 0xC2,  // 1 byte: 0x00 = modo polling
  CMD_SET_INHIBIT  = 0xC3,  // 1 byte: 0x00 = aceptar, 0x01 = inhibir
  CMD_SET_DIR      = 0xC4,  // 1 byte: 0x00 = aceptar en todas direcciones
  CMD_SET_OPTFUNC  = 0xC5,  // 2 bytes
  CMD_VERSION_REQ  = 0x88,  // respuesta: texto ASCII con moneda y versión
};

// ---- Estados del validador (respuesta a STATUS_REQ) ----
enum Status : uint8_t {
  ST_IDLING          = 0x11,
  ST_ACCEPTING       = 0x12,
  ST_ESCROW          = 0x13,  // dato: código de denominación (0x61..0x68)
  ST_STACKING        = 0x14,
  ST_VEND_VALID      = 0x15,  // el host debe responder ACK
  ST_STACKED         = 0x16,
  ST_REJECTING       = 0x17,  // dato: motivo del rechazo
  ST_RETURNING       = 0x18,
  ST_HOLDING         = 0x19,
  ST_DISABLED        = 0x1A,  // inhibido
  ST_INITIALIZE      = 0x1B,
  ST_POWER_UP        = 0x40,
  ST_POWER_UP_ACC    = 0x41,  // encendido con billete en el aceptador
  ST_POWER_UP_STK    = 0x42,  // encendido con billete en el stacker
  ST_STACKER_FULL    = 0x43,
  ST_STACKER_OPEN    = 0x44,
  ST_ACCEPTOR_JAM    = 0x45,
  ST_STACKER_JAM     = 0x46,
  ST_PAUSE           = 0x47,
  ST_CHEATED         = 0x48,
  ST_FAILURE         = 0x49,  // dato: código de fallo
  ST_COMM_ERROR      = 0x4A,
  ST_INVALID_CMD     = 0x4B,
};

inline uint16_t crc16(const uint8_t *p, size_t n) {
  uint16_t c = 0;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; i++) c = (c & 1) ? (c >> 1) ^ 0x8408 : (c >> 1);
  }
  return c;
}

// Construye una trama en 'out'. Devuelve su longitud (0 si no cabe).
inline size_t buildFrame(uint8_t cmd, const uint8_t *data, size_t dataLen,
                         uint8_t *out, size_t outSize) {
  size_t len = dataLen + 5;
  if (len > outSize || len > 255) return 0;
  out[0] = SYNC;
  out[1] = (uint8_t)len;
  out[2] = cmd;
  for (size_t i = 0; i < dataLen; i++) out[3 + i] = data[i];
  uint16_t c = crc16(out, len - 2);
  out[len - 2] = c & 0xFF;
  out[len - 1] = c >> 8;
  return len;
}

// Reconstruye tramas byte a byte. feed() devuelve true cuando hay una trama
// completa y con CRC correcto en frame()/len().
class Parser {
 public:
  void reset() { pos_ = 0; need_ = 0; }

  bool feed(uint8_t b) {
    if (pos_ == 0) {
      if (b != SYNC) return false;           // esperar sincronismo
      buf_[pos_++] = b;
      return false;
    }
    if (pos_ == 1) {
      if (b < 5 || b > MAX_FRAME) { reset(); return false; }
      need_ = b;
      buf_[pos_++] = b;
      return false;
    }
    buf_[pos_++] = b;
    if (pos_ < need_) return false;
    size_t n = need_;
    reset();
    uint16_t c = crc16(buf_, n - 2);
    if (buf_[n - 2] != (c & 0xFF) || buf_[n - 1] != (c >> 8)) {
      crcErrors_++;
      return false;
    }
    len_ = n;
    return true;
  }

  const uint8_t *frame() const { return buf_; }
  size_t len() const { return len_; }
  uint8_t cmd() const { return buf_[2]; }
  const uint8_t *data() const { return buf_ + 3; }
  size_t dataLen() const { return len_ - 5; }
  unsigned long crcErrors() const { return crcErrors_; }

 private:
  uint8_t buf_[MAX_FRAME];
  size_t pos_ = 0, need_ = 0, len_ = 0;
  unsigned long crcErrors_ = 0;
};

inline const char *statusName(uint8_t s) {
  switch (s) {
    case ST_IDLING:       return "IDLING (listo)";
    case ST_ACCEPTING:    return "ACCEPTING";
    case ST_ESCROW:       return "ESCROW";
    case ST_STACKING:     return "STACKING";
    case ST_VEND_VALID:   return "VEND VALID";
    case ST_STACKED:      return "STACKED";
    case ST_REJECTING:    return "REJECTING";
    case ST_RETURNING:    return "RETURNING";
    case ST_HOLDING:      return "HOLDING";
    case ST_DISABLED:     return "DISABLED (inhibido)";
    case ST_INITIALIZE:   return "INITIALIZE";
    case ST_POWER_UP:     return "POWER UP";
    case ST_POWER_UP_ACC: return "POWER UP (billete en aceptador)";
    case ST_POWER_UP_STK: return "POWER UP (billete en stacker)";
    case ST_STACKER_FULL: return "ERROR: stacker lleno";
    case ST_STACKER_OPEN: return "ERROR: stacker abierto";
    case ST_ACCEPTOR_JAM: return "ERROR: atasco en aceptador";
    case ST_STACKER_JAM:  return "ERROR: atasco en stacker";
    case ST_PAUSE:        return "PAUSE";
    case ST_CHEATED:      return "ERROR: intento de fraude";
    case ST_FAILURE:      return "ERROR: fallo";
    case ST_COMM_ERROR:   return "ERROR: comunicacion";
    case ST_INVALID_CMD:  return "COMANDO INVALIDO";
    default:              return "desconocido";
  }
}

}  // namespace id003
