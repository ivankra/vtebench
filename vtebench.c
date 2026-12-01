// Self-contained single-file C port of alacritty's vtebench.
//
// Generates the same payloads as vtebench's default benchmarks and
// writes the same results and .dat files.
//
// Build: cc -O2 -o vtebench vtebench.c -lz -lm
//
// Run it inside the terminal under test, never redirected:
//   ./vtebench --dat ghostty.dat
//
// Ported by claude-opus-5.5 high from the original Rust project:
// https://github.com/alacritty/vtebench at ead80032.
//
// SPDX-FileCopyrightText: 2017-2025 The vtebench contributors
// SPDX-FileCopyrightText: 2026 Ivan Krasilnikov
// SPDX-License-Identifier: Apache-2.0 OR MIT

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

// The vim session of the original sync_medium_cells benchmark; medium_cells is
// the same without the synchronized output (mode 2026) sequences.
// zlib-compressed, base64-encoded. Decompress to inspect the data:
// perl -MCompress::Zlib -MMIME::Base64 -0777 -ne 'print uncompress decode_base64 join"",/^    "(.+)"/mg' vtebench.c
#define VIM_SESSION_LEN 185737
static const char vim_session_zlib[] =
    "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"
    "+6//R4p/lnjt/1SX9tkNjV8hYQn6X/+vukzygjXHseY41hzHmuNYcxxrjmPNcaw5jjXHseY41hzHmuNYcxxrjmPNcaw5jjXHseY4"
    "1hzHmuNYcxxrjmPNcaw5jjXHseY41hzHguPppU6N6tSoTo3q1KhOjenUmE6N6dSYTo3p1JhOjenUmE6N6dSYTs3Wqdk6NVunZuvU"
    "bJ2arVOzdWq2Ts3Wqdk6tZFObaRTG+nURjq1kU5tpFMb6dRGOrWRTk3ax/8yZBQiSGLM8yw6fX4FWeZXOL0i6RVNr1h6ZadXo/Rq"
    "nF5NkqvJML1K05ikaUzSNCZpGpM0jYkNveqr0L303CsE9y0rheKzPn1J9CXVl0xf2vpypC/H+jLNtoWH+lKnhnVqWKeGdWrC6mUf"
    "JitXdjyiclt3V6P0/VGn98fp++NO70/S9yed3reGKYC47IJgaQSrGwLWCLgbAtEIpBsC1Qi0GwLTCKwbgiaj1Y2Nlqaj1Y2Pliak"
    "1Y2Rlqak1Y2TWHMSd+Mk1pzE3TiJNSdxN05izUncjZNYcxJ34yTWnMTdOIk1J3E3TmLNSdyNk1hzEnfjJNacxN04STQnSTdOEs1J"
    "0o2TRHOSdOMk0Zwk3ThJNCdJN04SzUnSjZNEc5J04yTRnCTdOEk0J0k3ThLNSdKNk1RzknbjJNWcpN04STUnaTdOUs1J2o2TVHOS"
    "duMk1Zyk3ThJNSdpN05SzUnajZNUc5J24yTVnKTdOMk0J1k3TjLNSdaNk0xzknXjJNOcZN04yTQnWTdOMs1J1o2TTHOSdeMk05xk"
    "3TjJNCdZN04yzUnWjZO25qTdjZO25qTdjZO24iS4tcba8zDWnoex9jyMtedhrD0PY+15GGvPw1h7HsbazzHRfo6JTm2iU5vo1CY6"
    "tYlObaJTm+jUJjq1iU7NGg4z11bmGmeuSeaaZq5Z5jrj8BtmPH7DjMtvmEnXyqRrZdK1MulamXStTLpWJt2sozHracy6GjO+Rivj"
    "bLQy3kYr4260Mv5GK+NwVL6H/9XB49DBydDBr9DBldDFedDFXdDFQdDFJdDFCdBl2d9lod9lad9lMd9l+d5lwd5lid5lUd5lGd5l"
    "4d1lqd1lcd1lOd1lAd1lydxlkdxlWdxlIdxl6dtlsdtledtlQdtlCdtl0dplmdplYdplKdpl8dlludllgdllSdllEdll2dhlodhl"
    "adhlMdhl+ddlwddliddlUddlGddl4dZlqdZlcdZlOdZlAdZlySUlPpaIphk5UauJWkxMtUQtJWolUQuJWkfUMiJONUucpoHTNHCa"
    "Bk7TIGkaJE2DpGmQNA2SpkHSNEiaBknTIGkaJE2DpmnQNA2apkHJGXrtRrt1HCU6LUuTZWmyLE2WpcmyNFmWJsvSZO00WTtN1k6T"
    "tdM07DQNO03DTtOw0zTsNA07TWOUpjFK0xilaYzSNEZpGqM0jVGaxihNY5SmkQa16JgWUyEtoxRyZApynEKOTUFOUsiJKUhrmGJa"
    "Q2OgOurIMhZ1ZGENio2BEg1KjIFSDUqNgTINyoyBalOyjNmSpY3JMmZNljYny5g9WdqgLGMWhbVFYWMWhbVFYWMWhbVFYWMWhbVF"
    "YWMWhbVFYWMWhbVFYWMWhbVFYWMWhbVFYWMWhbVFYWMWhbVFYWMWRbRFEWMWRbRFEWMWRbRFEWMWRbRFEWMWRbRFEWMWRbRFEWMW"
    "RbRFEWMWRbRFEWMWRbRFEWMWRbRFEWMWRbVFUWMWRbVFUWMWRbVFUWMWRbVFUWMWRbVFUWMWRbVFUWMWRbVFUWMWRbVFUWMWRbVF"
    "UWMWRbVFUWMWxbRFMWMWxbRFMWMWxbRFMWMWxbRFMWMWxbRFMWMWxbRFMWMWxbRFMWMWxbRFMWMWxbRFMWMWxSbphiA20b68iXbm"
    "TbQ3b6LdeRPtz5toh95Ee/Qm2qU30T69iXbqTbRXb6LdehPt15tox95Ee/Ym2rU30b69iXbuTbR3b6LdexPt35toB99Ee/gm2sU3"
    "0T6+iXbyTbSXb5JuCBKXOjWqU6M6NapTozo1qlNjOjWmU2M6NaZTYzo1plNjOjWmU2M6NaZTs3Vqtk7N1qnZOjVbp2br1Gydmq1T"
    "s3Vqtk5tpFMb6dRGOrWRTm2kUxvp1EY6tZFObaRTSzcEGdkPNDKCMjaCMjGCYsQ5aMgdaMgBaMjlZ8jJZ8itZ8iRZ8h1Z8hZZ8g9"
    "Z8ghZ8gFZ8jpZsjNZsixZsiVZsh5ZshdZshBZsglZsgJZsjtZcjRZci1ZciZZch9ZchhZchFZcgpZcgNZcjxZMjVZMi5ZMidZMiB"
    "ZMhlZMhJZMgtZMgRZMj1Y8jZY8i9Y8ihY8iFY8hpY8hNY8gxY8gVY8j5kj+pS1KoyccU0vfsmvf049/eLI/6QKavy49iIpmnT9dr"
    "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";

typedef struct {
    char *p;
    size_t len, cap;
} Buf;

static void put(Buf *b, const void *s, size_t n) {
    if (b->len + n > b->cap) {
        b->cap = (b->len + n) * 2;
        b->p = realloc(b->p, b->cap);
        if (!b->p) abort();
    }
    memcpy(b->p + b->len, s, n);
    b->len += n;
}

static void putf(Buf *b, const char *fmt, ...) {
    char tmp[128];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    put(b, tmp, (size_t)n);
}

static void put_utf8(Buf *b, unsigned c) {
    unsigned char u[4];
    size_t n;
    if (c < 0x80) u[0] = c, n = 1;
    else if (c < 0x800) u[0] = 0xc0 | c >> 6, u[1] = 0x80 | (c & 0x3f), n = 2;
    else if (c < 0x10000) u[0] = 0xe0 | c >> 12, u[1] = 0x80 | (c >> 6 & 0x3f), u[2] = 0x80 | (c & 0x3f), n = 3;
    else u[0] = 0xf0 | c >> 18, u[1] = 0x80 | (c >> 12 & 0x3f), u[2] = 0x80 | (c >> 6 & 0x3f), u[3] = 0x80 | (c & 0x3f), n = 4;
    put(b, u, n);
}

// Terminal size, as `tput cols` / `tput lines` in the original scripts.
static int cols, lines;
static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static void cursor_motion(Buf *setup, Buf *b) {
    (void)setup;
    for (const char *ch = alphabet; *ch; ch++) {
        int cs = 1, ce = cols, ls = 1, le = lines;
        for (;;) {
            int c = cs, l = ls;
            for (; c < ce; c++) putf(b, "\x1b[%d;%dH%c", l, c, *ch);
            for (; l < le; l++) putf(b, "\x1b[%d;%dH%c", l, c, *ch);
            for (; c > cs; c--) putf(b, "\x1b[%d;%dH%c", l, c, *ch);
            for (; l > ls; l--) putf(b, "\x1b[%d;%dH%c", l, c, *ch);
            cs++, ls++, ce--, le--;
            if (cs > ce || ls > le) break;
        }
    }
}

static void dense_cells(Buf *setup, Buf *b) {
    putf(setup, "\x1b[?1049h");
    int offset = 0;
    for (const char *ch = alphabet; *ch; ch++, offset++) {
        putf(b, "\x1b[H");
        for (int l = 1; l <= lines; l++)
            for (int c = 1; c <= cols; c++) {
                int i = l + c + offset;
                putf(b, "\x1b[38;5;%d;48;5;%d;1;3;4m%c", i % 156 + 100, 255 - i % 156 + 100, *ch);
            }
    }
}

static void light_cells(Buf *setup, Buf *b) {
    putf(setup, "\x1b[?1049h");
    for (const char *ch = alphabet; *ch; ch++) {
        putf(b, "\x1b[H");
        for (long i = 0; i < (long)cols * lines; i++) put(b, ch, 1);
    }
}

static void vim_session(Buf *b, int sync) {
    static const signed char d[128] = {
        ['A'] = 1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26,
        ['a'] = 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52,
        ['0'] = 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, ['+'] = 63, ['/'] = 64,
    };
    const char *s = vim_session_zlib;
    unsigned char *z = malloc(sizeof vim_session_zlib), *raw = malloc(VIM_SESSION_LEN);
    size_t zn = 0;
    unsigned acc = 0, bits = 0;
    for (; *s; s++) {
        unsigned char ch = (unsigned char)*s;
        if (ch >= 128 || !d[ch]) continue;
        acc = acc << 6 | (unsigned)(d[ch] - 1), bits += 6;
        if (bits >= 8) bits -= 8, z[zn++] = (unsigned char)(acc >> bits);
    }
    uLongf zlen = VIM_SESSION_LEN;
    if (uncompress(raw, &zlen, z, zn) != Z_OK || zlen != VIM_SESSION_LEN) abort();
    size_t n = zlen;
    for (size_t i = 0; i < n; i++) {
        if (!sync && i + 8 <= n && (!memcmp(raw + i, "\x1b[?2026h", 8) || !memcmp(raw + i, "\x1b[?2026l", 8))) {
            i += 7;
            continue;
        }
        put(b, raw + i, 1);
    }
    free(z);
    free(raw);
}

static void medium_cells(Buf *setup, Buf *b) { (void)setup, vim_session(b, 0); }
static void sync_medium_cells(Buf *setup, Buf *b) { (void)setup, vim_session(b, 1); }

// Note: the original fills the scrollback with /bin/sh running
// `for _ in {0..100000}; do printf "y\n"; done`. Shells with brace expansion
// (bash, macOS's /bin/sh) print 100001 lines, others (dash, Debian's /bin/sh)
// print one. /bin/sh is probed the same way so results stay comparable with
// the original on the same machine.
static void fill_scrollback(Buf *setup) {
    static int lines_out = -1;
    if (lines_out < 0) {
        FILE *p = popen("for _ in {0..1}; do printf y; done </dev/null 2>/dev/null", "r");
        int n = 0;
        if (p) {
            while (fgetc(p) == 'y') n++;
            pclose(p);
        }
        lines_out = n == 2 ? 100001 : 1;
    }
    for (int i = 0; i < lines_out; i++) putf(setup, "y\n");
}

static void scrolling(Buf *setup, Buf *b) { fill_scrollback(setup), putf(b, "y\n"); }
static void scrolling_bottom_region(Buf *setup, Buf *b) { putf(setup, "\x1b[?1049h\x1b[1;%dr", lines - 1), putf(b, "y\n"); }
static void scrolling_bottom_small_region(Buf *setup, Buf *b) { putf(setup, "\x1b[?1049h\x1b[1;%dr", lines / 2), putf(b, "y\n"); }
static void scrolling_top_small_region(Buf *setup, Buf *b) { putf(setup, "\x1b[?1049h\x1b[%d;%dr", lines / 2, lines), putf(b, "y\n"); }

// Note: unlike the other scripts, the original's setup here runs `tput lines`
// without the terminal attached, so it gets $LINES or else the terminfo default
// for $TERM (24 for common terminals, nothing if $TERM has no entry) rather
// than the real height. The same command is run here to keep results comparable.
static void scrolling_top_region(Buf *setup, Buf *b) {
    char l[32] = "";
    FILE *p = popen("tput lines </dev/null 2>/dev/null", "r");
    if (p) {
        if (!fgets(l, sizeof l, p)) l[0] = 0;
        pclose(p);
    }
    l[strcspn(l, "\n")] = 0;
    putf(setup, "\x1b[?1049h\x1b[2;%sr", l), putf(b, "y\n");
}

static void scrolling_fullscreen(Buf *setup, Buf *b) {
    fill_scrollback(setup);
    for (const char *ch = alphabet; *ch; ch++) {
        for (int i = 0; i < cols; i++) put(b, ch, 1);
        put(b, "\n", 1);
    }
}

static void unicode(Buf *setup, Buf *b) {
    static const unsigned ranges[][2] = {
        {0xa1, 0x304},     {0x370, 0x487},   {0x48a, 0x595},   {0x5be, 0x604},   {0x606, 0x614},   {0x61b, 0x64f},
        {0x660, 0x6da},    {0x6de, 0x6e3},   {0x6e5, 0x734},   {0x74b, 0x7aa},   {0x910, 0x945},   {0x949, 0x955},
        {0x958, 0xa36},    {0x10a1, 0x1164}, {0x1200, 0x167d}, {0x1d00, 0x1dc4}, {0x1dfa, 0x206a}, {0x2070, 0x20d4},
        {0x20f1, 0x28ff},  {0x2e80, 0x9fef}, {0xac00, 0xd7fb}, {0xa, 0xa},       {0x1f600, 0x1f64f}, {0xa, 0xa},
    };
    putf(setup, "\x1b[?1049h");
    for (size_t r = 0; r < sizeof ranges / sizeof *ranges; r++)
        for (unsigned c = ranges[r][0]; c <= ranges[r][1]; c++) put_utf8(b, c);
}

static const struct {
    const char *name;
    void (*gen)(Buf *setup, Buf *bench);
} benches[] = {
    {"cursor_motion", cursor_motion},
    {"dense_cells", dense_cells},
    {"light_cells", light_cells},
    {"medium_cells", medium_cells},
    {"scrolling", scrolling},
    {"scrolling_bottom_region", scrolling_bottom_region},
    {"scrolling_bottom_small_region", scrolling_bottom_small_region},
    {"scrolling_fullscreen", scrolling_fullscreen},
    {"scrolling_top_region", scrolling_top_region},
    {"scrolling_top_small_region", scrolling_top_small_region},
    {"sync_medium_cells", sync_medium_cells},
    {"unicode", unicode},
};
#define NBENCH (sizeof benches / sizeof *benches)

static void write_all(const void *p, size_t n) {
    const char *s = p;
    while (n > 0) {
        ssize_t w = write(STDOUT_FILENO, s, n);
        if (w < 0) {
            if (errno == EINTR) continue;
            return;
        }
        s += w, n -= (size_t)w;
    }
}

static double now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

// One sample: reset, setup, then time how long writing the payload blocks.
static size_t run_sample(const Buf *setup, const Buf *bench) {
    write_all("\x1b" "c", 2);
    write_all(setup->p, setup->len);
    double start = now();
    write_all(bench->p, bench->len);
    return (size_t)((now() - start) * 1000);
}

typedef struct {
    const char *name;
    size_t size, n, *samples, *sorted;
} Result;

static int cmp_size(const void *a, const void *b) {
    size_t x = *(const size_t *)a, y = *(const size_t *)b;
    return (x > y) - (x < y);
}

// Rounded to 2 decimals and printed like Rust's f64 Display.
static const char *fmt2(double v, char *out) {
    sprintf(out, "%.2f", round(v * 100) / 100);
    char *e = out + strlen(out) - 1;
    while (*e == '0') *e-- = 0;
    if (*e == '.') *e = 0;
    return out;
}

// Whether name is in the comma-separated list.
static int listed(const char *list, const char *name) {
    size_t n = strlen(name);
    for (const char *p = list; p; p = strchr(p, ','), p = p ? p + 1 : NULL)
        if (!strncmp(p, name, n) && (p[n] == ',' || !p[n])) return 1;
    return 0;
}

static void usage(int code) {
    fprintf(code ? stderr : stdout,
            "Usage: vtebench [OPTIONS]\n"
            "  -s, --silent           Do not print results to stdout\n"
            "  -b, --benchmarks LIST  Comma-separated benchmark names [default: all]\n"
            "      --warmup NUM       Number of warmup iterations [default: 1]\n"
            "      --min-bytes BYTES  Minimum number of bytes per sample [default: 1048576]\n"
            "      --max-samples NUM  Maximum number of samples per benchmark\n"
            "      --max-secs SECS    Maximum number of seconds per benchmark [default: 10]\n"
            "      --dat FILE         Output results to a Gnuplot compatible DAT file\n"
            "      --dump NAME        Print a benchmark's setup and payload, unrepeated\n");
    exit(code);
}

// A non-negative decimal number, or a usage error (as clap in the original).
static unsigned long long num(const char *v) {
    const char *d = v + (*v == '+');
    char *end;
    errno = 0;
    unsigned long long n = strtoull(d, &end, 10);
    if (*d < '0' || *d > '9' || *end || errno) usage(2);
    return n;
}

int main(int argc, char **argv) {
    int silent = 0;
    size_t warmup = 1, min_bytes = 1048576, max_samples = (size_t)-1;
    unsigned long long max_secs = 10;
    const char *only = NULL, *dat = NULL, *dump = NULL;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i], *v = i + 1 < argc ? argv[i + 1] : NULL;
        if (!strcmp(a, "-s") || !strcmp(a, "--silent")) silent = 1;
        else if (!strcmp(a, "-h") || !strcmp(a, "--help")) usage(0);
        else if (!v) usage(2);
        else if (!strcmp(a, "-b") || !strcmp(a, "--benchmarks")) only = v, i++;
        else if (!strcmp(a, "--warmup")) warmup = num(v), i++;
        else if (!strcmp(a, "--min-bytes")) min_bytes = num(v), i++;
        else if (!strcmp(a, "--max-samples")) max_samples = num(v), i++;
        else if (!strcmp(a, "--max-secs")) max_secs = num(v), i++;
        else if (!strcmp(a, "--dat")) dat = v, i++;
        else if (!strcmp(a, "--dump")) dump = v, i++;
        else usage(2);
    }
    if (!dump && !isatty(STDOUT_FILENO)) {
        fprintf(stderr, "vtebench: stdout must be the terminal under test, not a file or pipe\n");
        return 1;
    }

    Result results[NBENCH];
    size_t nresults = 0;
    for (size_t k = 0; k < NBENCH; k++) {
        const char *name = benches[k].name;
        if (dump && strcmp(dump, name)) continue;
        if (only && !listed(only, name)) continue;
        if (!dump) printf("Loading %s...\n", name), fflush(stdout);
        // As in the original, --min-bytes 0 skips every benchmark.
        if (!dump && min_bytes == 0) continue;

        // Generated at the current terminal size, just before running it.
        struct winsize ws = {0};
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) < 0 && ioctl(STDIN_FILENO, TIOCGWINSZ, &ws) < 0) {
            int fd = open("/dev/tty", O_RDONLY);
            if (fd >= 0) ioctl(fd, TIOCGWINSZ, &ws), close(fd);
        }
        if (!ws.ws_col || !ws.ws_row) ws.ws_col = 80, ws.ws_row = 24;
        // As `tput cols`/`tput lines` in the original scripts: $COLUMNS and
        // $LINES override the terminal size when set. Note: if $TERM has no
        // terminfo entry, the original's tput calls print nothing and its
        // payloads come out malformed; this port uses the real size instead.
        const char *e;
        if ((e = getenv("COLUMNS")) && atoi(e) > 0) ws.ws_col = (unsigned short)atoi(e);
        if ((e = getenv("LINES")) && atoi(e) > 0) ws.ws_row = (unsigned short)atoi(e);
        cols = ws.ws_col, lines = ws.ws_row;
        Buf setup = {0}, one = {0}, bench = {0};
        benches[k].gen(&setup, &one);

        if (dump) {
            write_all(setup.p, setup.len);
            write_all(one.p, one.len);
            return 0;
        }

        // Repeated in full until at least min_bytes.
        for (size_t count = (min_bytes - 1) / one.len + 1; count > 0; count--) put(&bench, one.p, one.len);

        for (size_t w = 0; w < warmup; w++) run_sample(&setup, &bench);
        Result *r = &results[nresults++];
        *r = (Result){.name = name, .size = bench.len};
        size_t cap = 64;
        r->samples = malloc(cap * sizeof *r->samples);
        double end = now() + max_secs;
        while (r->n < max_samples && now() < end) {
            if (r->n == cap) r->samples = realloc(r->samples, (cap *= 2) * sizeof *r->samples);
            r->samples[r->n++] = run_sample(&setup, &bench);
        }
        write_all("\x1b" "c", 2);
        if (r->n == 0) r->samples[r->n++] = 0;
        r->sorted = malloc(r->n * sizeof *r->sorted);
        memcpy(r->sorted, r->samples, r->n * sizeof *r->sorted);
        qsort(r->sorted, r->n, sizeof *r->sorted, cmp_size);
        free(setup.p), free(one.p), free(bench.p);
    }
    if (dump) {
        fprintf(stderr, "vtebench: no benchmark named %s\n", dump);
        return 1;
    }

    if (!silent) {
        printf("Results:\n");
        for (size_t k = 0; k < nresults; k++) {
            Result *r = &results[k];
            double mean = 0, var = 0;
            for (size_t i = 0; i < r->n; i++) mean += r->samples[i];
            mean /= r->n;
            for (size_t i = 0; i < r->n && r->n > 1; i++) var += pow(r->samples[i] - mean, 2) / (r->n - 1);
            size_t p90 = (r->n * 90 + 99) / 100;
            char a[32], b[32], c[32];
            printf("\n  %s (%zu samples @ %s MiB):\n    %sms avg (90%% < %zums) +-%sms\n", r->name, r->n,
                   fmt2(r->size / 1048576., a), fmt2(mean, b), r->sorted[p90 ? p90 - 1 : 0], fmt2(sqrt(var), c));
        }
    }

    if (dat) {
        FILE *f = fopen(dat, "w");
        if (!f) {
            // Reported without failing, as in the original.
            fprintf(stderr, "Unable to write DAT file: %s (os error %d)\n", strerror(errno), errno);
            return 0;
        }
        size_t rows = 0;
        for (size_t k = 0; k < nresults; k++) {
            fprintf(f, "%s ", results[k].name);
            if (results[k].n > rows) rows = results[k].n;
        }
        fputc('\n', f);
        for (size_t i = 0; i < rows; i++) {
            for (size_t k = 0; k < nresults; k++)
                i < results[k].n ? fprintf(f, "%zu ", results[k].samples[i]) : fprintf(f, "_ ");
            fputc('\n', f);
        }
        fclose(f);
    }
    return 0;
}
