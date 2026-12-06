#ifndef CHECKSUMS_H
#define CHECKSUMS_H

#include <stddef.h>
#include <stdint.h>

#define CHECKSUM_OP_COUNT 9
#define CHECKSUM_VALUE_COUNT 256

/* 8-bit checksum function pointer */
typedef uint8_t (*checksum_fn)(const uint8_t *data, size_t len);

/* checksum operation name and function */
typedef struct {
    const char *name;
    checksum_fn fn;
} checksum_op_t;

/* sum bytes mod 256 (0 if empty) */
uint8_t checksum_add(const uint8_t *data, size_t len);

/* subtract bytes left-to-right mod 256 (0 if empty) */
uint8_t checksum_sub(const uint8_t *data, size_t len);

/* multiply bytes mod 256 (0 if empty) */
uint8_t checksum_mul(const uint8_t *data, size_t len);

/* divide bytes left-to-right, skipping zero divisors (0 if empty) */
uint8_t checksum_div(const uint8_t *data, size_t len);

/* bitwise and across bytes (0 if empty) */
uint8_t checksum_and(const uint8_t *data, size_t len);

/* bitwise or across bytes (0 if empty) */
uint8_t checksum_or(const uint8_t *data, size_t len);

/* bitwise xor across bytes (0 if empty) */
uint8_t checksum_xor(const uint8_t *data, size_t len);

/* bitwise xnor left-to-right: ~(a ^ b) (0 if empty) */
uint8_t checksum_xnor(const uint8_t *data, size_t len);

/* rotate accumulator left 1 bit before xoring each byte (0 if empty) */
uint8_t checksum_rot_xor(const uint8_t *data, size_t len);

/* return static array of all nine operations */
const checksum_op_t *checksum_get_operations(void);

#endif /* checksums.h */
