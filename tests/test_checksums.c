#include "checksums.h"

#include <stdio.h>
#include <stdlib.h>

static int g_failures = 0;

static void check_eq_u8(const char *label, uint8_t actual, uint8_t expected) {
    if (actual != expected) {
        fprintf(stderr, "FAIL [%s]: expected %u (0x%02X), got %u (0x%02X)\n",
                label, expected, expected, actual, actual);
        g_failures++;
    }
}

static void check_true(const char *label, int cond) {
    if (!cond) {
        fprintf(stderr, "FAIL [%s]: condition was false\n", label);
        g_failures++;
    }
}

static void test_empty_and_single_byte(void) {
    const checksum_op_t *ops = checksum_get_operations();
    const uint8_t single_a = 'a';
    const uint8_t single_ff = 0xFF;
    const uint8_t single_zero = 0x00;

    for (size_t i = 0; i < CHECKSUM_OP_COUNT; i++) {
        check_true("op entry has name and fn", ops[i].name != NULL && ops[i].fn != NULL);
        check_eq_u8(ops[i].name, ops[i].fn(NULL, 0), 0);
        check_eq_u8(ops[i].name, ops[i].fn(&single_a, 0), 0);
        check_eq_u8(ops[i].name, ops[i].fn(&single_a, 1), 'a');
        check_eq_u8(ops[i].name, ops[i].fn(&single_ff, 1), 0xFF);
        check_eq_u8(ops[i].name, ops[i].fn(&single_zero, 1), 0x00);
    }
}

static void test_arithmetic_ops(void) {
    const uint8_t abc[] = {'a', 'b', 'c'}; /* 97, 98, 99 */
    const uint8_t wrap_add[] = {200, 100};
    check_eq_u8("add abc", checksum_add(abc, sizeof(abc)), 38); /* 294 mod 256 */
    check_eq_u8("add wrap", checksum_add(wrap_add, sizeof(wrap_add)), 44);

    const uint8_t sub_basic[] = {100, 30, 20};
    const uint8_t sub_wrap[] = {10, 20};
    const uint8_t ab[] = {'a', 'b'};
    check_eq_u8("sub basic", checksum_sub(sub_basic, sizeof(sub_basic)), 50);
    check_eq_u8("sub wrap", checksum_sub(sub_wrap, sizeof(sub_wrap)), 246);
    check_eq_u8("sub ab", checksum_sub(ab, sizeof(ab)), 255);

    const uint8_t mul_basic[] = {12, 5};
    const uint8_t mul_wrap[] = {20, 20};
    const uint8_t mul_zero[] = {0x80, 0x02};
    check_eq_u8("mul basic", checksum_mul(mul_basic, sizeof(mul_basic)), 60);
    check_eq_u8("mul wrap", checksum_mul(mul_wrap, sizeof(mul_wrap)), 144);
    check_eq_u8("mul mod256 zero", checksum_mul(mul_zero, sizeof(mul_zero)), 0);

    const uint8_t div_basic[] = {200, 5, 4};
    const uint8_t div_skip_zero[] = {200, 0, 5, 0};
    const uint8_t div_all_zero_tail[] = {42, 0, 0};
    const uint8_t div_trunc[] = {50, 100};
    const uint8_t div_zero_num[] = {0, 5};
    check_eq_u8("div basic", checksum_div(div_basic, sizeof(div_basic)), 10);
    check_eq_u8("div skip zero", checksum_div(div_skip_zero, sizeof(div_skip_zero)), 40);
    check_eq_u8("div only zero divisors", checksum_div(div_all_zero_tail, sizeof(div_all_zero_tail)), 42);
    check_eq_u8("div trunc", checksum_div(div_trunc, sizeof(div_trunc)), 0);
    check_eq_u8("div zero numerator", checksum_div(div_zero_num, sizeof(div_zero_num)), 0);
}

static void test_bitwise_ops(void) {
    const uint8_t and_vec[] = {0xF3, 0x5A, 0x3C};
    check_eq_u8("and vec", checksum_and(and_vec, sizeof(and_vec)), 0x10);

    const uint8_t or_vec[] = {0x12, 0x44, 0x80};
    check_eq_u8("or vec", checksum_or(or_vec, sizeof(or_vec)), 0xD6);

    const uint8_t xor_comp[] = {0xAA, 0x55};
    const uint8_t xor_same[] = {0xAA, 0xAA};
    const uint8_t ab[] = {'a', 'b'};
    check_eq_u8("xor complement", checksum_xor(xor_comp, sizeof(xor_comp)), 0xFF);
    check_eq_u8("xor same", checksum_xor(xor_same, sizeof(xor_same)), 0x00);
    check_eq_u8("xor ab", checksum_xor(ab, sizeof(ab)), 0x03);

    const uint8_t xnor3[] = {0x12, 0x34, 0x56};
    check_eq_u8("xnor complement", checksum_xnor(xor_comp, sizeof(xor_comp)), 0x00);
    check_eq_u8("xnor same", checksum_xnor(xor_same, sizeof(xor_same)), 0xFF);
    check_eq_u8("xnor 3 bytes", checksum_xnor(xnor3, sizeof(xnor3)), 0x70);

    const uint8_t rot_wrap[] = {0x80, 0x00};
    const uint8_t abc[] = {'a', 'b', 'c'};
    const uint8_t ba[] = {'b', 'a'};
    check_eq_u8("rot_xor wrap bit7->bit0", checksum_rot_xor(rot_wrap, sizeof(rot_wrap)), 0x01);
    check_eq_u8("rot_xor abc", checksum_rot_xor(abc, sizeof(abc)), 0x22);
    check_true("rot_xor order sensitive",
               checksum_rot_xor(ab, sizeof(ab)) != checksum_rot_xor(ba, sizeof(ba)));
}

int main(void) {
    test_empty_and_single_byte();
    test_arithmetic_ops();
    test_bitwise_ops();

    if (g_failures > 0) {
        fprintf(stderr, "%d test(s) failed.\n", g_failures);
        return EXIT_FAILURE;
    }

    printf("All checksum tests passed.\n");
    return EXIT_SUCCESS;
}
