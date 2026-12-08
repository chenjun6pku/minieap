#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "gbconv.h"

/* Declared here until the new API is added to gbconv.h. */
extern int utf8_to_gbk(const char *src, size_t srclen, char *dst, size_t dstlen);
extern int utf8_is_valid(const char *src, size_t srclen);

static int failures;

#define CHECK(cond, ...) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: "); \
        fprintf(stderr, __VA_ARGS__); \
        fprintf(stderr, "\n"); \
        failures++; \
    } \
} while (0)

static void test_gbk_low_half_decodes_correctly(void) {
    /* GBK 0x81 0x40 is U+4E02 (丂); its UTF-8 encoding is E4 B8 82. */
    const char gbk[] = { (char)0x81, (char)0x40 };
    char out[8] = { 0 };
    size_t n = gbconv8(gbk, sizeof(gbk), out, sizeof(out));

    CHECK(n == 4, "gbconv8 length: got %zu, want 4", n);
    CHECK((unsigned char)out[0] == 0xE4 &&
          (unsigned char)out[1] == 0xB8 &&
          (unsigned char)out[2] == 0x82 &&
          out[3] == 0,
          "gbconv8 bytes: got %02X %02X %02X %02X",
          (unsigned char)out[0], (unsigned char)out[1],
          (unsigned char)out[2], (unsigned char)out[3]);
}

static void test_gbk_high_half_still_decodes_correctly(void) {
    /* GBK 0xD3 0xD0 is U+6709 (有); its UTF-8 encoding is E6 9C 89. */
    const char gbk[] = { (char)0xD3, (char)0xD0 };
    char out[8] = { 0 };
    size_t n = gbconv8(gbk, sizeof(gbk), out, sizeof(out));

    CHECK(n == 4, "gbconv8 high-half length: got %zu, want 4", n);
    CHECK((unsigned char)out[0] == 0xE6 &&
          (unsigned char)out[1] == 0x9C &&
          (unsigned char)out[2] == 0x89 &&
          out[3] == 0,
          "gbconv8 high-half bytes: got %02X %02X %02X %02X",
          (unsigned char)out[0], (unsigned char)out[1],
          (unsigned char)out[2], (unsigned char)out[3]);
}

static void test_utf8_to_gbk_ascii(void) {
    char out[32] = { 0 };
    int n = utf8_to_gbk("internet", strlen("internet"), out, sizeof(out));

    CHECK(n == 8, "ascii length: got %d, want 8", n);
    CHECK(memcmp(out, "internet", 8) == 0, "ascii bytes mismatch");
}

static void test_utf8_to_gbk_chinese_service(void) {
    /* 有线1x上网 */
    const char *utf8 = "\xE6\x9C\x89\xE7\xBA\xBF" "1x"
                       "\xE4\xB8\x8A\xE7\xBD\x91";
    const unsigned char expected[] = {
        0xD3, 0xD0, 0xCF, 0xDF, 0x31, 0x78,
        0xC9, 0xCF, 0xCD, 0xF8
    };
    char out[32] = { 0 };
    int n = utf8_to_gbk(utf8, strlen(utf8), out, sizeof(out));

    CHECK(n == (int)sizeof(expected),
          "chinese length: got %d, want %zu", n, sizeof(expected));
    if (n == (int)sizeof(expected)) {
        CHECK(memcmp(out, expected, sizeof(expected)) == 0,
              "chinese bytes mismatch");
    }
}

static void test_utf8_to_gbk_padded_service_field(void) {
    /* The RJv3 service field is 32 bytes and must be zero-padded. */
    const char *utf8 = "\xE6\x9C\x89\xE7\xBA\xBF" "1x"
                       "\xE4\xB8\x8A\xE7\xBD\x91";
    const unsigned char expected[] = {
        0xD3, 0xD0, 0xCF, 0xDF, 0x31, 0x78,
        0xC9, 0xCF, 0xCD, 0xF8
    };
    char field[32] = { 0 };
    int n = utf8_to_gbk(utf8, strlen(utf8), field, sizeof(field));
    int i;
    int tail_is_zero = 1;

    CHECK(n == (int)sizeof(expected),
          "padded length: got %d, want %zu", n, sizeof(expected));
    if (n != (int)sizeof(expected)) {
        return;
    }
    CHECK(memcmp(field, expected, sizeof(expected)) == 0,
          "padded bytes mismatch");
    for (i = n; i < (int)sizeof(field); i++) {
        if (field[i] != 0) {
            tail_is_zero = 0;
        }
    }
    CHECK(tail_is_zero, "padding was not zeroed");
}

static void test_utf8_to_gbk_exact_32_bytes(void) {
    /* 16 copies of 线: 16 * 2 = 32 GBK bytes. */
    char utf8[16 * 3 + 1] = { 0 };
    char out[32] = { 0 };
    int i;
    for (i = 0; i < 16; i++) {
        memcpy(utf8 + i * 3, "\xE7\xBA\xBF", 3);
    }

    int n = utf8_to_gbk(utf8, strlen(utf8), out, sizeof(out));

    CHECK(n == 32, "exact32 length: got %d, want 32", n);
    if (n == 32) {
        int ok = 1;
        for (i = 0; i < 16; i++) {
            if ((unsigned char)out[i * 2] != 0xCF ||
                (unsigned char)out[i * 2 + 1] != 0xDF) {
                ok = 0;
            }
        }
        CHECK(ok, "exact32 bytes mismatch");
    }
}

static void test_utf8_to_gbk_buffer_too_small(void) {
    const char *utf8 = "\xE6\x9C\x89\xE7\xBA\xBF" "1x"
                       "\xE4\xB8\x8A\xE7\xBD\x91";
    char out[9] = { 0 };
    int n = utf8_to_gbk(utf8, strlen(utf8), out, sizeof(out));

    CHECK(n == -1, "small buffer: got %d, want -1", n);
}

static void test_utf8_to_gbk_empty(void) {
    char out[1] = { 0 };
    int n = utf8_to_gbk("", 0, out, sizeof(out));
    CHECK(n == 0, "empty: got %d, want 0", n);
}

static void test_utf8_to_gbk_invalid_utf8(void) {
    const char bad[] = { (char)0xFF };
    char out[8] = { 0 };
    int n = utf8_to_gbk(bad, sizeof(bad), out, sizeof(out));
    CHECK(n == -1, "invalid utf8: got %d, want -1", n);
}

static void test_utf8_to_gbk_rejects_non_bmp(void) {
    const char emoji[] = "\xF0\x9F\x98\x80"; /* U+1F600 */
    char out[8] = { 0 };
    int n = utf8_to_gbk(emoji, sizeof(emoji) - 1, out, sizeof(out));
    CHECK(n == -1, "4-byte utf8: got %d, want -1", n);
}

static void test_utf8_to_gbk_rejects_unmappable(void) {
    const char snowman[] = "\xE2\x98\x83"; /* U+2603, not in GBK */
    char out[8] = { 0 };
    int n = utf8_to_gbk(snowman, sizeof(snowman) - 1, out, sizeof(out));
    CHECK(n == -1, "unmappable: got %d, want -1", n);
}

static void test_utf8_is_valid_accepts_common_sequences(void) {
    const char ascii[] = "internet";
    const char chinese[] = "\xE6\x9C\x89\xE7\xBA\xBF";
    const char emoji[] = "\xF0\x9F\x98\x80";

    CHECK(utf8_is_valid(ascii, sizeof(ascii) - 1) == 1,
          "valid ascii was rejected");
    CHECK(utf8_is_valid(chinese, sizeof(chinese) - 1) == 1,
          "valid chinese was rejected");
    CHECK(utf8_is_valid(emoji, sizeof(emoji) - 1) == 1,
          "valid 4-byte UTF-8 was rejected");
}

static void test_utf8_is_valid_rejects_invalid_sequences(void) {
    const char lone_ff[] = { (char)0xFF };
    const char truncated[] = { (char)0xE6, (char)0x9C };
    const char overlong[] = { (char)0xC0, (char)0x80 };
    const char surrogate[] = { (char)0xED, (char)0xA0, (char)0x80 };
    const char too_large[] = { (char)0xF4, (char)0x90, (char)0x80, (char)0x80 };

    CHECK(utf8_is_valid(lone_ff, sizeof(lone_ff)) == 0,
          "lone 0xFF was accepted");
    CHECK(utf8_is_valid(truncated, sizeof(truncated)) == 0,
          "truncated sequence was accepted");
    CHECK(utf8_is_valid(overlong, sizeof(overlong)) == 0,
          "overlong sequence was accepted");
    CHECK(utf8_is_valid(surrogate, sizeof(surrogate)) == 0,
          "surrogate was accepted");
    CHECK(utf8_is_valid(too_large, sizeof(too_large)) == 0,
          "codepoint above U+10FFFF was accepted");
}

int main(void) {
    test_gbk_low_half_decodes_correctly();
    test_gbk_high_half_still_decodes_correctly();
    test_utf8_to_gbk_ascii();
    test_utf8_to_gbk_chinese_service();
    test_utf8_to_gbk_padded_service_field();
    test_utf8_to_gbk_exact_32_bytes();
    test_utf8_to_gbk_buffer_too_small();
    test_utf8_to_gbk_empty();
    test_utf8_to_gbk_invalid_utf8();
    test_utf8_to_gbk_rejects_non_bmp();
    test_utf8_to_gbk_rejects_unmappable();
    test_utf8_is_valid_accepts_common_sequences();
    test_utf8_is_valid_rejects_invalid_sequences();

    if (failures) {
        fprintf(stderr, "%d test(s) failed\n", failures);
        return 1;
    }

    printf("all gbconv tests passed\n");
    return 0;
}
