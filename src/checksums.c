#include "checksums.h"

uint8_t checksum_add(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = 0;
    for (size_t i = 0; i < len; i++) {
        acc = (uint8_t)(acc + data[i]);
    }
    return acc;
}

uint8_t checksum_sub(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        acc = (uint8_t)(acc - data[i]);
    }
    return acc;
}

uint8_t checksum_mul(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        acc = (uint8_t)((unsigned int)acc * (unsigned int)data[i]);
    }
    return acc;
}

uint8_t checksum_div(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        if (data[i] != 0) {
            acc = (uint8_t)(acc / data[i]);
        }
    }
    return acc;
}

uint8_t checksum_and(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        acc = (uint8_t)(acc & data[i]);
    }
    return acc;
}

uint8_t checksum_or(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        acc = (uint8_t)(acc | data[i]);
    }
    return acc;
}

uint8_t checksum_xor(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        acc = (uint8_t)(acc ^ data[i]);
    }
    return acc;
}

uint8_t checksum_xnor(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = data[0];
    for (size_t i = 1; i < len; i++) {
        acc = (uint8_t)~((unsigned int)(acc ^ data[i]));
    }
    return acc;
}

uint8_t checksum_rot_xor(const uint8_t *data, size_t len) {
    if (data == NULL || len == 0) {
        return 0;
    }

    uint8_t acc = 0;
    for (size_t i = 0; i < len; i++) {
        uint8_t rotated = (uint8_t)(((unsigned int)acc << 1) | ((unsigned int)acc >> 7));
        acc = (uint8_t)(rotated ^ data[i]);
    }
    return acc;
}

const checksum_op_t *checksum_get_operations(void) {
    static const checksum_op_t ops[CHECKSUM_OP_COUNT] = {
        {"Addition (+)", checksum_add},
        {"Subtraction (-)", checksum_sub},
        {"Multiplication (*)", checksum_mul},
        {"Division (/)", checksum_div},
        {"Bitwise AND (&)", checksum_and},
        {"Bitwise OR (|)", checksum_or},
        {"Bitwise XOR (^)", checksum_xor},
        {"Bitwise XNOR (~^)", checksum_xnor},
        {"Rotating XOR", checksum_rot_xor},
    };
    return ops;
}
