// ctype.c - character classes of LIBCMT's "C" locale.
//
// The game never calls setlocale, so LIBCMT's ctype functions read the static
// table _pctype points to (0x002B91D8, index -1 = EOF .. 255). The flags of
// 0..127 are the usual ASCII classes; 128..255 have none. LIBCMT does not check
// the range: a negative `char` other than EOF reads the bytes before the table.
// Those reads are reproduced from guest memory, where the original table is.
#include "pon_libc.h"

#define ORIGINAL_PCTYPE 0x002B91D8u

unsigned pon_ctype(int c) {
    if (c < -1 || c > 255) {
#ifdef PON_LIBC_TEST
        return 0;
#else
        return *(const volatile u16*)(ORIGINAL_PCTYPE + 2u * (u32)c);
#endif
    }
    if (c < 0 || c >= 0x80) return 0;
    if (c < 0x20) return c >= 0x09 && c <= 0x0D ? CT_CONTROL | CT_SPACE : CT_CONTROL;
    if (c == 0x20) return CT_SPACE | CT_BLANK;
    if (c >= '0' && c <= '9') return CT_DIGIT | CT_HEX;
    if (c >= 'A' && c <= 'Z') return c <= 'F' ? CT_UPPER | CT_HEX : CT_UPPER;
    if (c >= 'a' && c <= 'z') return c <= 'f' ? CT_LOWER | CT_HEX : CT_LOWER;
    if (c == 0x7F) return CT_CONTROL;
    return CT_PUNCT;
}

int PON_NAME(isdigit)(int c) { return pon_ctype(c) & CT_DIGIT; }
int PON_NAME(isspace)(int c) { return pon_ctype(c) & CT_SPACE; }
int PON_NAME(isalnum)(int c) { return pon_ctype(c) & (CT_ALPHA | CT_DIGIT); }
int PON_NAME(isalpha)(int c) { return pon_ctype(c) & CT_ALPHA; }
int PON_NAME(isupper)(int c) { return pon_ctype(c) & CT_UPPER; }
int PON_NAME(islower)(int c) { return pon_ctype(c) & CT_LOWER; }
int PON_NAME(isxdigit)(int c) { return pon_ctype(c) & CT_HEX; }
int PON_NAME(tolower)(int c) { return pon_ctype(c) & CT_UPPER ? c + 0x20 : c; }
int PON_NAME(toupper)(int c) { return pon_ctype(c) & CT_LOWER ? c - 0x20 : c; }
