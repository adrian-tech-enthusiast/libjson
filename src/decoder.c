/**
 * @file decoder.c
 * @brief Refuse a JSON text that is being read, and tell its end from a zero byte inside of it.
 */

#include "decoder.h"

/** {@inheritdoc} */
void json_internal_refuse(struct json_decoder *decoder, const char *stop, const char *reason) {
  // Whoever reads the text stops at a zero byte, as at the end. Only here somebody asks which
  // of the two it was.
  if (*stop == '\0' && stop != decoder->end) {
    decoder->position = stop;
    decoder->reason = "JSON has no zero byte";
    return;
  }
  decoder->reason = reason;
}
