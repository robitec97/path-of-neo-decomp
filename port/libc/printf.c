// printf.c - sprintf, vsprintf and _vsnprintf: LIBCMT's _output (0x001FF287).
//
// The format is parsed by LIBCMT's state machine (its class/transition table is
// copied below), so odd formats behave as on the Xbox: an unknown character
// after '%' is printed, 'I64'/'I32', 'h', 'l', 'w', '#', %p as 8 upper-case hex
// digits, "(null)" for NULL strings, %S/%ls/%C/%lc wide (16-bit) characters
// converted by the "C" locale's wctomb (a character above 255 ends the text).
// Floating point goes through LIBCMT's _cftoe/_cftof/_cftog on 17 significant
// digits (float.c): 3-digit exponents ("1.000000e+000"), half-up rounding of
// those digits ("%.2f" of 0.125 is "0.13"), "1.#INF00", "-1.#IND00", "1.#QNAN0".
#include "pon_libc.h"

int pon_fltout(double x, char* man, int* decpt, int* sign);

// ---- the output stream (a string FILE: _ptr, _cnt, _base) -------------------------------------
typedef struct {
    char* ptr;        // NULL: only count (LIBCMT: _IOSTRG with _base == NULL)
    int cnt;          // room left; writing past it fails (_flsbuf on a string is EOF)
    int count_only;
} sink;

static void write_char(char ch, sink* f, int* n) {
    if (f->count_only) {
        ++*n;
        return;
    }
    if (--f->cnt >= 0) {
        *f->ptr++ = ch;
        ++*n;
    } else {
        *n = -1;
    }
}

static void write_multi_char(char ch, int num, sink* f, int* n) {
    while (num > 0) {
        num--;
        write_char(ch, f, n);
        if (*n == -1) break;
    }
}

static void write_string(const char* s, int len, sink* f, int* n) {
    if (f->count_only) {
        *n += len;
        return;
    }
    while (len > 0) {
        len--;
        write_char(*s++, f, n);
        if (*n == -1) break;
    }
}

// The "C" locale's wctomb (0x00202EC4).
static int wctomb_c(char* s, u16 wc) {
    if (wc > 0xFF) return -1;
    *s = (char)wc;
    return 1;
}

// ---- floating point: _cfltcvt and helpers (0x001FD460-0x001FD86E) ---------------------------
typedef struct {
    int sign;         // '-' or ' '
    int decpt;
    char* mantissa;
} strflt;

static void cvt_shift(char* s, int dist) {   // shift(s, dist): make room at s
    if (dist) {
        size_t len = PON_NAME(strlen)(s) + 1;
        PON_NAME(memmove)(s + dist, s, len);
    }
}

// _fptostr: `digits` digits of the mantissa (zero-padded) at buf, rounded half up
// on the next one; a carry out of the first digit moves the decimal point.
static void fptostr(char* buf, int digits, strflt* pflt) {
    char* pbuf = buf;
    char* mantissa = pflt->mantissa;
    *pbuf++ = '0';
    while (digits > 0) {
        *pbuf++ = *mantissa ? *mantissa++ : '0';
        digits--;
    }
    *pbuf = 0;
    if (digits >= 0 && (signed char)*mantissa >= '5') {
        pbuf--;
        while (*pbuf == '9') *pbuf-- = '0';
        *pbuf += 1;
    }
    if (*buf == '1') {
        pflt->decpt++;
    } else {
        size_t len = PON_NAME(strlen)(buf + 1) + 1;
        PON_NAME(memmove)(buf, buf + 1, len);
    }
}

static char* cftoe2(char* buf, int ndec, int caps, strflt* pflt, int g_fmt) {
    if (g_fmt) cvt_shift(buf + (pflt->sign == '-'), ndec > 0);
    char* p = buf;
    if (pflt->sign == '-') *p++ = '-';
    if (ndec > 0) {
        *p = *(p + 1);
        *++p = '.';
    }
    p = PON_NAME(strcpy)(p + ndec + !g_fmt, "e+000");
    if (caps) *p = 'E';
    p++;
    if (*pflt->mantissa != '0') {
        int exp = pflt->decpt - 1;
        if (exp < 0) {
            exp = -exp;
            *p = '-';
        }
        p++;
        if (exp >= 100) {
            *p += (char)(exp / 100);
            exp %= 100;
        }
        p++;
        if (exp >= 10) {
            *p += (char)(exp / 10);
            exp %= 10;
        }
        p[1] += (char)exp;
    }
    return buf;
}

static char* cftof2(char* buf, int ndec, strflt* pflt, int g_fmt) {
    int decpt = pflt->decpt - 1;
    if (g_fmt && decpt == ndec) {
        char* q = buf + (pflt->sign == '-') + decpt;
        q[0] = '0';
        q[1] = 0;
    }
    char* p = buf;
    if (pflt->sign == '-') *p++ = '-';
    if (pflt->decpt <= 0) {
        cvt_shift(p, 1);
        *p++ = '0';
    } else {
        p += pflt->decpt;
    }
    if (ndec > 0) {
        cvt_shift(p, 1);
        *p++ = '.';
        if (pflt->decpt < 0) {
            int zeros = -pflt->decpt;
            if (g_fmt || ndec >= zeros) ndec = zeros;
            cvt_shift(p, ndec);
            PON_NAME(memset)(p, '0', (size_t)ndec);
        }
    }
    return buf;
}

static void fltout(double x, strflt* flt, char* resstr) {
    pon_fltout(x, resstr, &flt->decpt, &flt->sign);
    flt->mantissa = resstr;
}

static void cftoe(double x, char* buf, int ndec, int caps) {
    strflt flt;
    char resstr[24];
    fltout(x, &flt, resstr);
    fptostr(buf + (flt.sign == '-') + (ndec > 0), ndec + 1, &flt);
    cftoe2(buf, ndec, caps, &flt, 0);
}

static void cftof(double x, char* buf, int ndec) {
    strflt flt;
    char resstr[24];
    fltout(x, &flt, resstr);
    fptostr(buf + (flt.sign == '-'), flt.decpt + ndec, &flt);
    cftof2(buf, ndec, &flt, 0);
}

static void cftog(double x, char* buf, int ndec, int caps) {
    strflt flt;
    char resstr[24];
    fltout(x, &flt, resstr);
    int magnitude = flt.decpt - 1;
    char* b = buf + (flt.sign == '-');
    fptostr(b, ndec, &flt);
    int mag2 = flt.decpt - 1;
    int round_expansion = magnitude < mag2;
    if (mag2 < -4 || mag2 >= ndec) {
        cftoe2(buf, ndec, caps, &flt, 1);
    } else {
        if (round_expansion) {   // drop the digit the rounding carry added
            while (*b++) {
            }
            b[-2] = 0;
        }
        cftof2(buf, ndec, &flt, 1);
    }
}

static void cfltcvt(double x, char* buf, int format, int precision, int caps) {
    if (format == 'e' || format == 'E') cftoe(x, buf, precision, caps);
    else if (format == 'f') cftof(x, buf, precision);
    else cftog(x, buf, precision, caps);
}

// _cropzeros: drop trailing zeros of the fraction (and a bare decimal point).
static void cropzeros(char* buf) {
    while (*buf && *buf != '.') buf++;
    if (*buf++) {
        while (*buf && *buf != 'e' && *buf != 'E') buf++;
        char* stop = buf--;
        while (*buf == '0') buf--;
        if (*buf == '.') buf--;
        while ((*++buf = *stop++) != 0) {
        }
    }
}

// _forcdecpt: insert a decimal point after the leading digits.
static void forcdecpt(char* buf) {
    if (*buf != 'e' && *buf != 'E') {
        do {
            buf++;
        } while (pon_ctype((u8)*buf) & CT_DIGIT);
    }
    char hold = *buf;
    *buf++ = '.';
    char next;
    do {
        next = *buf;
        *buf = hold;
        hold = next;
    } while (*buf++);
}

// ---- _output ---------------------------------------------------------------------------------
// LIBCMT's __lookuptable (0x002B9060): for ' '..'x' the character class in the low
// nibble; the high nibbles are the next state, at [class * 8 + state].
static const u8 lookuptable[0x59] = {
    0x06, 0x00, 0x00, 0x06, 0x00, 0x01, 0x00, 0x00, 0x10, 0x00, 0x03, 0x06, 0x00, 0x06, 0x02, 0x10,
    0x04, 0x45, 0x45, 0x45, 0x05, 0x05, 0x05, 0x05, 0x05, 0x35, 0x30, 0x00, 0x50, 0x00, 0x00, 0x00,
    0x00, 0x20, 0x28, 0x38, 0x50, 0x58, 0x07, 0x08, 0x00, 0x37, 0x30, 0x30, 0x57, 0x50, 0x07, 0x00,
    0x00, 0x20, 0x20, 0x08, 0x00, 0x00, 0x00, 0x00, 0x08, 0x60, 0x68, 0x60, 0x60, 0x60, 0x60, 0x00,
    0x00, 0x70, 0x70, 0x78, 0x78, 0x78, 0x78, 0x08, 0x07, 0x08, 0x00, 0x00, 0x07, 0x00, 0x08, 0x08,
    0x08, 0x00, 0x00, 0x08, 0x00, 0x08, 0x00, 0x07, 0x08,
};

enum { ST_NORMAL, ST_PERCENT, ST_FLAG, ST_WIDTH, ST_DOT, ST_PRECIS, ST_SIZE, ST_TYPE };
enum {
    FL_SIGN = 0x1, FL_SIGNSP = 0x2, FL_LEFT = 0x4, FL_LEADZERO = 0x8, FL_LONG = 0x10, FL_SHORT = 0x20,
    FL_SIGNED = 0x40, FL_ALTERNATE = 0x80, FL_NEGATIVE = 0x100, FL_FORCEOCTAL = 0x200, FL_WIDECHAR = 0x800,
    FL_I64 = 0x8000,
};
enum { BUFFERSIZE = 512, CVTBUFSIZE = 349, MAXPRECISION = 512 };

static const char nullstring[] = "(null)";
static const u16 wnullstring[] = {'(', 'n', 'u', 'l', 'l', ')', 0};

// Counted string of %Z (ANSI_STRING / UNICODE_STRING).
typedef struct {
    s16 Length;
    s16 MaximumLength;
    char* Buffer;
} counted_string;

static int output(sink* stream, const char* format, va_list ap) {
    int charsout = 0;
    int state = ST_NORMAL;
    int flags = 0, fldwidth = 0, precision = -1, prefixlen = 0, capexp = 0, no_output = 0;
    int radix = 10, hexadd = 0, textlen = 0, bufferiswide = 0;
    char prefix[2] = {0, 0};
    char buffer[BUFFERSIZE + 8];
    static char cvtbuf[CVTBUFSIZE + MAXPRECISION + 8];   // LIBCMT mallocs one above 163 digits
    const char* text = buffer;
    const u16* wtext = NULL;
    char ch;

    while ((ch = *format++) != 0 && charsout >= 0) {
        int chclass = ch < ' ' || ch > 'x' ? 0 : lookuptable[ch - ' '] & 0xF;
        state = lookuptable[chclass * 8 + state] >> 4;
        switch (state) {
        case ST_NORMAL:
        normal_state:
            bufferiswide = 0;
            write_char(ch, stream, &charsout);
            break;
        case ST_PERCENT:
            prefixlen = fldwidth = no_output = capexp = 0;
            flags = 0;
            precision = -1;
            bufferiswide = 0;
            break;
        case ST_FLAG:
            switch (ch) {
            case '-': flags |= FL_LEFT; break;
            case '+': flags |= FL_SIGN; break;
            case ' ': flags |= FL_SIGNSP; break;
            case '#': flags |= FL_ALTERNATE; break;
            case '0': flags |= FL_LEADZERO; break;
            }
            break;
        case ST_WIDTH:
            if (ch == '*') {
                fldwidth = va_arg(ap, int);
                if (fldwidth < 0) {
                    flags |= FL_LEFT;
                    fldwidth = -fldwidth;
                }
            } else {
                fldwidth = fldwidth * 10 + (ch - '0');
            }
            break;
        case ST_DOT:
            precision = 0;
            break;
        case ST_PRECIS:
            if (ch == '*') {
                precision = va_arg(ap, int);
                if (precision < 0) precision = -1;
            } else {
                precision = precision * 10 + (ch - '0');
            }
            break;
        case ST_SIZE:
            switch (ch) {
            case 'l': flags |= FL_LONG; break;
            case 'h': flags |= FL_SHORT; break;
            case 'w': flags |= FL_WIDECHAR; break;
            case 'I':
                if (format[0] == '6' && format[1] == '4') {
                    format += 2;
                    flags |= FL_I64;
                } else if (format[0] == '3' && format[1] == '2') {
                    format += 2;
                    flags &= ~FL_I64;
                } else if (format[0] == 'd' || format[0] == 'i' || format[0] == 'o' || format[0] == 'u' ||
                           format[0] == 'x' || format[0] == 'X') {
                } else {
                    state = ST_NORMAL;
                    goto normal_state;
                }
                break;
            }
            break;
        case ST_TYPE: {
            char* heapbuf_text = NULL;
            switch (ch) {
            case 'C':
                if (!(flags & (FL_SHORT | FL_LONG | FL_WIDECHAR))) flags |= FL_WIDECHAR;
                // fall through
            case 'c':
                if (flags & (FL_LONG | FL_WIDECHAR)) {
                    u16 wc = (u16)va_arg(ap, int);
                    textlen = wctomb_c(buffer, wc);
                    if (textlen < 0) no_output = 1;
                } else {
                    buffer[0] = (char)va_arg(ap, int);
                    textlen = 1;
                }
                text = buffer;
                break;
            case 'Z': {
                const counted_string* pstr = va_arg(ap, const counted_string*);
                if (!pstr || !pstr->Buffer) {
                    text = nullstring;
                    textlen = (int)PON_NAME(strlen)(text);
                } else if (flags & FL_WIDECHAR) {
                    wtext = (const u16*)pstr->Buffer;
                    textlen = pstr->Length / 2;
                    bufferiswide = 1;
                } else {
                    bufferiswide = 0;
                    text = pstr->Buffer;
                    textlen = pstr->Length;
                }
                break;
            }
            case 'S':
                if (!(flags & (FL_SHORT | FL_LONG | FL_WIDECHAR))) flags |= FL_WIDECHAR;
                // fall through
            case 's': {
                int i = precision == -1 ? INT_MAX : precision;
                if (flags & (FL_LONG | FL_WIDECHAR)) {
                    wtext = va_arg(ap, const u16*);
                    if (!wtext) wtext = wnullstring;
                    bufferiswide = 1;
                    const u16* p = wtext;
                    while (i-- && *p) p++;
                    textlen = (int)(p - wtext);
                } else {
                    text = va_arg(ap, const char*);
                    if (!text) text = nullstring;
                    const char* p = text;
                    while (i-- && *p) p++;
                    textlen = (int)(p - text);
                }
                break;
            }
            case 'n': {
                void* p = va_arg(ap, void*);
                if (flags & FL_SHORT) *(s16*)p = (s16)charsout;
                else *(int*)p = charsout;
                no_output = 1;
                break;
            }
            case 'E':
            case 'G':
                capexp = 1;
                ch += 'a' - 'A';
                // fall through
            case 'e':
            case 'f':
            case 'g': {
                flags |= FL_SIGNED;
                char* out = buffer;
                if (precision < 0) {
                    precision = 6;
                } else if (precision == 0 && ch == 'g') {
                    precision = 1;
                } else {
                    if (precision > MAXPRECISION) precision = MAXPRECISION;
                    if (precision > BUFFERSIZE - CVTBUFSIZE) out = heapbuf_text = cvtbuf;
                }
                double x = va_arg(ap, double);
                cfltcvt(x, out, ch, precision, capexp);
                if ((flags & FL_ALTERNATE) && precision == 0) forcdecpt(out);
                if (ch == 'g' && !(flags & FL_ALTERNATE)) cropzeros(out);
                if (*out == '-') {
                    flags |= FL_NEGATIVE;
                    out++;
                }
                text = out;
                textlen = (int)PON_NAME(strlen)(out);
                break;
            }
            case 'd':
            case 'i':
                flags |= FL_SIGNED;
                radix = 10;
                goto common_int;
            case 'u':
                radix = 10;
                goto common_int;
            case 'p':
                precision = 8;
                // fall through
            case 'X':
                hexadd = 'A' - '9' - 1;
                goto common_hex;
            case 'x':
                hexadd = 'a' - '9' - 1;
            common_hex:
                radix = 16;
                if (flags & FL_ALTERNATE) {
                    prefix[0] = '0';
                    prefix[1] = (char)('x' - 'a' + '9' + 1 + hexadd);
                    prefixlen = 2;
                }
                goto common_int;
            case 'o':
                radix = 8;
                if (flags & FL_ALTERNATE) flags |= FL_FORCEOCTAL;
            common_int: {
                u64 number;
                s64 l;
                if (flags & FL_I64) {
                    l = va_arg(ap, s64);
                } else if (flags & FL_SHORT) {
                    int v = va_arg(ap, int);
                    l = flags & FL_SIGNED ? (s64)(s16)v : (s64)(u16)v;
                } else {
                    int v = va_arg(ap, int);
                    l = flags & FL_SIGNED ? (s64)v : (s64)(u32)v;
                }
                if ((flags & FL_SIGNED) && l < 0) {
                    number = 0 - (u64)l;
                    flags |= FL_NEGATIVE;
                } else {
                    number = (u64)l;
                }
                if (!(flags & FL_I64)) number &= 0xFFFFFFFFu;
                if (precision < 0) {
                    precision = 1;
                } else {
                    flags &= ~FL_LEADZERO;
                    if (precision > MAXPRECISION) precision = MAXPRECISION;
                }
                if (number == 0) prefixlen = 0;
                char* t = &buffer[BUFFERSIZE - 1];
                while (precision-- > 0 || number != 0) {
                    int digit = (int)(number % (u32)radix) + '0';
                    number /= (u32)radix;
                    if (digit > '9') digit += hexadd;
                    *t-- = (char)digit;
                }
                textlen = (int)(&buffer[BUFFERSIZE - 1] - t);
                ++t;
                if ((flags & FL_FORCEOCTAL) && (textlen == 0 || t[0] != '0')) {
                    *--t = '0';
                    ++textlen;
                }
                text = t;
                break;
            }
            default:
                // LIBCMT prints whatever text the previous conversion left; nothing here.
                textlen = 0;
                text = buffer;
                break;
            }

            if (!no_output) {
                if (flags & FL_SIGNED) {
                    if (flags & FL_NEGATIVE) {
                        prefix[0] = '-';
                        prefixlen = 1;
                    } else if (flags & FL_SIGN) {
                        prefix[0] = '+';
                        prefixlen = 1;
                    } else if (flags & FL_SIGNSP) {
                        prefix[0] = ' ';
                        prefixlen = 1;
                    }
                }
                int padding = fldwidth - textlen - prefixlen;
                if (!(flags & (FL_LEFT | FL_LEADZERO))) write_multi_char(' ', padding, stream, &charsout);
                write_string(prefix, prefixlen, stream, &charsout);
                if ((flags & FL_LEADZERO) && !(flags & FL_LEFT)) write_multi_char('0', padding, stream, &charsout);
                if (bufferiswide && textlen > 0) {
                    const u16* p = wtext;
                    int count = textlen;
                    while (count--) {
                        char mb[4];
                        int retval = wctomb_c(mb, *p++);
                        if (retval <= 0) break;
                        write_string(mb, retval, stream, &charsout);
                        if (charsout < 0) break;
                    }
                } else {
                    write_string(text, textlen, stream, &charsout);
                }
                if (flags & FL_LEFT) write_multi_char(' ', padding, stream, &charsout);
            }
            (void)heapbuf_text;
            break;
        }
        }
    }
    return charsout;
}

// ---- entry points ----------------------------------------------------------------------------
int PON_NAME(vsprintf)(char* buf, const char* fmt, va_list ap) {
    sink s = {buf, INT_MAX, buf == NULL};
    int n = output(&s, fmt, ap);
    if (buf) write_char(0, &s, &(int){0});
    return n;
}

int PON_NAME(sprintf)(char* buf, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = PON_NAME(vsprintf)(buf, fmt, ap);
    va_end(ap);
    return n;
}

// _vsnprintf: at most `count` characters; the terminating 0 only if it fits.
// Returns the length, or -1 if the text did not fit.
int PON_NAME(_vsnprintf)(char* buf, size_t count, const char* fmt, va_list ap) {
    sink s = {buf, (int)count, buf == NULL};
    int n = output(&s, fmt, ap);
    if (buf) write_char(0, &s, &(int){0});
    return n;
}

int PON_NAME(_snprintf)(char* buf, size_t count, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = PON_NAME(_vsnprintf)(buf, count, fmt, ap);
    va_end(ap);
    return n;
}

void pon_libc_log(const char* fmt, ...) {
    char text[512];
    va_list ap;
    va_start(ap, fmt);
    PON_NAME(_vsnprintf)(text, sizeof text - 1, fmt, ap);
    va_end(ap);
    text[sizeof text - 1] = 0;
    host_log(text);
}

void pon_libc_abort(const char* fmt, ...) {
    char text[512];
    va_list ap;
    va_start(ap, fmt);
    PON_NAME(_vsnprintf)(text, sizeof text - 1, fmt, ap);
    va_end(ap);
    text[sizeof text - 1] = 0;
    host_abort(text);
}
