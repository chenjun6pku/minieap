#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "packet_plugin_rjv3_priv.h"

static int failures;

#define CHECK(cond, ...) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: "); \
        fprintf(stderr, __VA_ARGS__); \
        fprintf(stderr, "\n"); \
        failures++; \
    } \
} while (0)

static void test_utf8_service_is_converted_and_padded(void) {
    /* 有线1x上网 */
    const char *utf8 = "\xE6\x9C\x89\xE7\xBA\xBF" "1x"
                       "\xE4\xB8\x8A\xE7\xBD\x91";
    const unsigned char expected[] = {
        0xD3, 0xD0, 0xCF, 0xDF, 0x31, 0x78,
        0xC9, 0xCF, 0xCD, 0xF8
    };
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int tail_is_zero = 1;

    memset(field, 0xAA, sizeof(field));
    int ret = rjv3_format_service_name(field, sizeof(field), utf8);

    CHECK(ret == 0, "utf8 service: got %d, want 0", ret);
    CHECK(memcmp(field, expected, sizeof(expected)) == 0,
          "utf8 service bytes mismatch");
    for (i = (int)sizeof(expected); i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            tail_is_zero = 0;
        }
    }
    CHECK(tail_is_zero, "utf8 service field was not zero-padded");
}

static void test_ascii_service_is_padded(void) {
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int tail_is_zero = 1;

    memset(field, 0xAA, sizeof(field));
    int ret = rjv3_format_service_name(field, sizeof(field), "internet");

    CHECK(ret == 0, "ascii service: got %d, want 0", ret);
    CHECK(memcmp(field, "internet", 8) == 0, "ascii service bytes mismatch");
    for (i = 8; i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            tail_is_zero = 0;
        }
    }
    CHECK(tail_is_zero, "ascii service field was not zero-padded");
}

static void test_raw_gbk_service_is_preserved(void) {
    /* 有线1x上网, already GBK encoded. This is not valid UTF-8. */
    const char gbk[] = {
        (char)0xD3, (char)0xD0, (char)0xCF, (char)0xDF,
        (char)0x31, (char)0x78, (char)0xC9, (char)0xCF,
        (char)0xCD, (char)0xF8, 0
    };
    const unsigned char expected[] = {
        0xD3, 0xD0, 0xCF, 0xDF, 0x31, 0x78,
        0xC9, 0xCF, 0xCD, 0xF8
    };
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int tail_is_zero = 1;

    memset(field, 0xAA, sizeof(field));
    int ret = rjv3_format_service_name(field, sizeof(field), gbk);

    CHECK(ret == 0, "raw GBK service: got %d, want 0", ret);
    CHECK(memcmp(field, expected, sizeof(expected)) == 0,
          "raw GBK service bytes mismatch");
    for (i = (int)sizeof(expected); i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            tail_is_zero = 0;
        }
    }
    CHECK(tail_is_zero, "raw GBK service field was not zero-padded");
}

static void test_exactly_32_bytes(void) {
    /* 16 copies of 线: 16 * 2 = 32 GBK bytes. */
    char utf8[16 * 3 + 1] = { 0 };
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int pairs_ok = 1;

    for (i = 0; i < 16; i++) {
        memcpy(utf8 + i * 3, "\xE7\xBA\xBF", 3);
    }

    int ret = rjv3_format_service_name(field, sizeof(field), utf8);

    CHECK(ret == 0, "exact32: got %d, want 0", ret);
    for (i = 0; i < 16; i++) {
        if (field[i * 2] != 0xCF || field[i * 2 + 1] != 0xDF) {
            pairs_ok = 0;
        }
    }
    CHECK(pairs_ok, "exact32 bytes mismatch");
}

static void test_unmappable_utf8_is_rejected_and_cleared(void) {
    const char snowman[] = "\xE2\x98\x83"; /* U+2603, valid UTF-8, not GBK */
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int all_zero = 1;

    memset(field, 0xAA, sizeof(field));
    int ret = rjv3_format_service_name(field, sizeof(field), snowman);

    CHECK(ret == -1, "unmappable utf8: got %d, want -1", ret);
    for (i = 0; i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            all_zero = 0;
        }
    }
    CHECK(all_zero, "unmappable utf8 should clear the field");
}

static void test_non_bmp_utf8_is_rejected_and_cleared(void) {
    const char emoji[] = "\xF0\x9F\x98\x80"; /* U+1F600, valid UTF-8, not GBK */
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int all_zero = 1;

    memset(field, 0xAA, sizeof(field));
    int ret = rjv3_format_service_name(field, sizeof(field), emoji);

    CHECK(ret == -1, "emoji: got %d, want -1", ret);
    for (i = 0; i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            all_zero = 0;
        }
    }
    CHECK(all_zero, "emoji should clear the field");
}

static void test_too_long_utf8_is_rejected(void) {
    /* 17 copies of 线 would need 34 GBK bytes. */
    char utf8[17 * 3 + 1] = { 0 };
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;

    for (i = 0; i < 17; i++) {
        memcpy(utf8 + i * 3, "\xE7\xBA\xBF", 3);
    }

    int ret = rjv3_format_service_name(field, sizeof(field), utf8);
    CHECK(ret == -1, "too long utf8: got %d, want -1", ret);
}

static void test_too_long_raw_service_is_rejected(void) {
    uint8_t field[RJV3_SIZE_SERVICE];
    int i;
    int all_zero = 1;

    memset(field, 0xAA, sizeof(field));
    int ret = rjv3_format_service_name(field, sizeof(field),
                                       "123456789012345678901234567890123");
    CHECK(ret == -1, "too long raw: got %d, want -1", ret);
    for (i = 0; i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            all_zero = 0;
        }
    }
    CHECK(all_zero, "too long raw should clear the field");
}

int main(void) {
    test_utf8_service_is_converted_and_padded();
    test_ascii_service_is_padded();
    test_raw_gbk_service_is_preserved();
    test_exactly_32_bytes();
    test_unmappable_utf8_is_rejected_and_cleared();
    test_non_bmp_utf8_is_rejected_and_cleared();
    test_too_long_utf8_is_rejected();
    test_too_long_raw_service_is_rejected();

    if (failures) {
        fprintf(stderr, "%d test(s) failed\n", failures);
        return 1;
    }

    printf("all service name tests passed\n");
    return 0;
}
