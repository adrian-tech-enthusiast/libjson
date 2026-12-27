/**
 * @file decoder.h
 * @brief A JSON text that is being read: the place in it, and why it is refused.
 */

#ifndef DECODER_H
#define DECODER_H

/**
 * A JSON text that is being decoded.
 */
struct json_decoder {

  /**
   * The next character of the text. After a refusal, the place that the reason belongs to.
   *
   * @var const char *position.
   */
  const char *position;

  /**
   * Why the text was refused, or NULL when it wasn't. A decoding that fails
   * without a reason here had no memory.
   *
   * @var const char *reason.
   */
  const char *reason;
};

#endif // DECODER_H
