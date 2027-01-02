/* dangerouscreatures95 -- XScreenSaver hack: the Microsoft Plus! 95 "Dangerous Creatures" scene.
 *
 * All artwork, sounds, sprite positions and animation scripts are read at
 * run time from your own copy of Dangerous Creatures.dll; none are included here.
 *
 * Build: make            Run in a window: ./dangerouscreatures95 -window -dll /path/Dangerous Creatures.dll
 */
#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>

static void die(const char *msg) { fprintf(stderr, "dangerouscreatures95: %s\n", msg); exit(1); }

/* ------------------------------------------------------------ DLL access */

static uint8_t *dll;
static size_t dll_len;

static void need(size_t off, size_t n) { if (off > dll_len || n > dll_len - off) die("truncated or unexpected DLL"); }
static uint16_t f16(size_t o) { need(o, 2); return dll[o] | dll[o+1] << 8; }
static uint32_t f32(size_t o) { need(o, 4); return f16(o) | (uint32_t)f16(o+2) << 16; }

/* virtual address -> file offset */
static size_t va_off(uint32_t va)
{
    size_t pe = f32(0x3c), opt = pe + 24, sec = opt + f16(pe + 20);
    uint32_t rva = va - f32(opt + 28);
    for (int i = 0; i < f16(pe + 6); i++, sec += 40) {
        uint32_t start = f32(sec + 12), size = f32(sec + 16);
        if (rva >= start && rva < start + size) return f32(sec + 20) + rva - start;
    }
    die("address outside DLL sections");
    return 0;
}

/* does a directory entry name match the string (uncased ASCII)? */
static int name_is(size_t root, uint32_t name, const char *s)
{
    if (!(name & 0x80000000u)) return 0;
    size_t o = root + (name & 0x7fffffff), n = f16(o);
    if (n != strlen(s)) return 0;
    for (size_t i = 0; i < n; i++) if (f16(o + 2 + 2*i) != (uint8_t)s[i]) return 0;
    return 1;
}

/* type < 0 selects the named type "WAVE" */
static const uint8_t *resource(int type, int id, size_t *len)
{
    size_t pe = f32(0x3c), opt = pe + 24;
    uint32_t base_va = f32(opt + 28);
    size_t root = va_off(base_va + f32(opt + 96 + 16)), dir = root;
    int want[2] = { type, id };
    for (int level = 0; level < 3; level++) {
        int n = f16(dir + 12) + f16(dir + 14), i;
        uint32_t child = 0;
        for (i = 0; i < n; i++) {
            uint32_t name = f32(dir + 16 + 8*i);
            if (level == 2 || (level == 0 && type < 0 ? name_is(root, name, "WAVE")
                                                      : name == (uint32_t)want[level])) { child = f32(dir + 20 + 8*i); break; }
        }
        if (i == n) die("missing resource (is this the Dangerous Creatures theme's Dangerous Creatures.dll?)");
        if (level < 2) dir = root + (child & 0x7fffffff);
        else {
            size_t e = root + child, o = va_off(base_va + f32(e));
            *len = f32(e + 4);
            need(o, *len);
            return dll + o;
        }
    }
    return NULL;
}

/* ----------------------------------- PKWARE DCL "implode" decompression */

typedef struct { const uint8_t *in; size_t len, pos; uint32_t buf; int cnt; } Bits;
typedef struct { short count[16], symbol[64]; } Huff;

static int bits(Bits *b, int n)
{
    while (b->cnt < n) {
        if (b->pos >= b->len) die("compressed data ends early");
        b->buf |= (uint32_t)b->in[b->pos++] << b->cnt;
        b->cnt += 8;
    }
    int v = b->buf & ((1u << n) - 1);
    b->buf >>= n; b->cnt -= n;
    return v;
}

static void construct(Huff *h, const uint8_t *rep, int n)
{
    short length[64], offs[16];
    int sym = 0;
    for (int i = 0; i < n; i++)
        for (int k = (rep[i] >> 4) + 1; k; k--) length[sym++] = rep[i] & 15;
    memset(h->count, 0, sizeof h->count);
    for (int i = 0; i < sym; i++) h->count[length[i]]++;
    offs[1] = 0;
    for (int l = 1; l < 15; l++) offs[l+1] = offs[l] + h->count[l];
    for (int i = 0; i < sym; i++) if (length[i]) h->symbol[offs[length[i]]++] = i;
}

static int decode(Bits *b, const Huff *h)
{
    int code = 0, first = 0, index = 0;
    for (int l = 1; l < 14; l++) {
        code |= bits(b, 1) ^ 1;
        if (code < first + h->count[l]) return h->symbol[index + code - first];
        index += h->count[l];
        first = (first + h->count[l]) << 1;
        code <<= 1;
    }
    die("bad compressed data");
    return 0;
}

static void explode(const uint8_t *in, size_t len, uint8_t *out, size_t outlen)
{
    static const uint8_t lenrep[] = { 2, 35, 36, 53, 38, 23 };
    static const uint8_t distrep[] = { 2, 20, 53, 230, 247, 151, 248 };
    static const short base[16] = { 3,2,4,5,6,7,8,9,10,12,16,24,40,72,136,264 };
    static const char extra[16] = { 0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8 };
    Huff lh, dh;
    Bits b = { in, len, 0, 0, 0 };
    size_t n = 0;
    construct(&lh, lenrep, sizeof lenrep);
    construct(&dh, distrep, sizeof distrep);
    int coded_literals = bits(&b, 8), dict = bits(&b, 8);
    if (coded_literals || dict < 4 || dict > 6) die("unsupported compression variant");
    for (;;) {
        if (bits(&b, 1)) {
            int s = decode(&b, &lh);
            int length = base[s] + bits(&b, extra[s]);
            if (length == 519) break;
            int low = length == 2 ? 2 : dict;
            size_t dist = (size_t)decode(&b, &dh) << low;
            dist += bits(&b, low) + 1;
            if (dist > n || n + length > outlen) die("bad compressed data");
            for (; length; length--, n++) out[n] = out[n - dist];
        } else {
            if (n >= outlen) die("bad compressed data");
            out[n++] = bits(&b, 8);
        }
    }
    if (n != outlen) die("decompressed size mismatch");
}

/* ----------------------------------------------------------------- sprites */

#define CLEAR 0x01000000u       /* transparent pixel marker */

typedef struct { int w, h, frames; uint32_t *pix; } Image;   /* w = one frame */
static Image images[9];         /* image descriptors 8600..8608 */

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static Image *image_for(int desc_id)
{
    if (desc_id < 8600 || desc_id > 8608) die("unexpected image id");
    Image *im = &images[desc_id - 8600];
    if (im->pix) return im;

    size_t len;
    const uint8_t *d = resource(257, desc_id, &len);
    int bmp_id = d[2] | d[3] << 8, frames = le32(d + 8);
    uint32_t key = le32(d + 4);                              /* 0x00BBGGRR */
    const uint8_t *z = resource(261, bmp_id, &len);
    size_t size = le32(z);
    if (size < 1078 || size > 1 << 24) die("bad bitmap size");
    uint8_t *bmp = malloc(size);
    if (!bmp) die("out of memory");
    explode(z + 4, len - 4, bmp, size);

    size_t off = le32(bmp + 10), hdr = le32(bmp + 14);
    int w = le32(bmp + 18), h = le32(bmp + 22), stride = (w + 3) & ~3;
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096 || frames <= 0 || off + (size_t)stride*h > size
        || 14 + hdr + 1024 > size) die("unsupported bitmap");
    const uint8_t *pal = bmp + 14 + hdr;
    im->w = w / frames; im->h = h; im->frames = frames;
    uint32_t *pix = malloc((size_t)w * h * 4);
    if (!pix) die("out of memory");
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const uint8_t *c = pal + 4 * bmp[off + (size_t)(h-1-y)*stride + x];
            uint32_t bgr = (uint32_t)c[0] << 16 | c[1] << 8 | c[2];
            pix[(size_t)y*w + x] = bgr == key ? CLEAR : (uint32_t)c[2] << 16 | c[1] << 8 | c[0];
        }
    free(bmp);
    im->pix = pix;
    return im;
}

/* sprite (resource type 256) = image + list of movement/frame sequences */
typedef struct { Image *img; int nseq; int seq[8]; } Sprite;

static Sprite load_sprite(int res_id)
{
    size_t len;
    const uint8_t *d = resource(256, res_id, &len);
    Sprite s;
    s.img = image_for(d[0] | d[1] << 8);
    s.nseq = d[2] | d[3] << 8;
    if (s.nseq > 8 || (size_t)(4 + 2*s.nseq) > len) die("bad sprite");
    for (int i = 0; i < s.nseq; i++) s.seq[i] = d[4+2*i] | d[5+2*i] << 8;
    return s;
}

/* ------------------------------------------------------------------ canvas */

typedef struct { int x0, y0, x1, y1; } Rect;
static int W, H;                        /* scene size in original pixels */
static uint32_t *canvas, *scenery;      /* composed frame, leaves */

static void blit(uint32_t *dst, const Image *im, int frame, int x, int y, Rect clip)
{
    int x0 = x > clip.x0 ? x : clip.x0, x1 = x + im->w < clip.x1 ? x + im->w : clip.x1;
    int y0 = y > clip.y0 ? y : clip.y0, y1 = y + im->h < clip.y1 ? y + im->h : clip.y1;
    int sheet = im->w * im->frames;
    if (frame < 0 || frame >= im->frames) frame = 0;
    for (int j = y0; j < y1; j++) {
        const uint32_t *src = im->pix + (size_t)(j - y)*sheet + frame*im->w - x;
        uint32_t *out = dst + (size_t)j*W;
        for (int i = x0; i < x1; i++) if (src[i] != CLEAR) out[i] = src[i];
    }
}

/* Screen-relative placement, as in the original engine */
static void anchor(int code, int *x, int *y)
{
    if (code == 2 || code == 3 || code == 7) *x = W - *x;
    else if (code == 5 || code == 6 || code == 8) *x += W/2;
    if (code == 3 || code == 4 || code == 8) *y = H - *y;
    else if (code == 5 || code == 7 || code == 9) *y += H/2;
}

static int between(int a, int b) { return a + (int)((double)(b - a) * rand() / RAND_MAX); }

/* ----------------------------------------------------- scene tables (.data) */

#define VA_STATIC       0x7e4b6000u   /* background pieces, 0x54 each */
#define VA_NSTATIC      0x7e4b6054u
#define VA_ACTOR        0x7e4b6058u   /* actors, 0x9e each */
#define VA_NACTOR       0x7e4b699cu
#define VA_STEP         0x7e4b69a0u   /* script steps, 0x40 each */
#define VA_SCRIPT       0x7e4b7028u   /* {first step, last step} */
#define NSTEP           26
#define NSCRIPT         15
#define TICK            55L           /* ms per unit of the tables' delays */

static uint16_t v16(uint32_t va) { return f16(va_off(va)); }
static int32_t  v32(uint32_t va) { return (int32_t)f32(va_off(va)); }

/* step record fields */
enum { S_SEQ = 2, S_TYPE = 6, S_COUNT = 0xa, S_DUR = 0x12, S_PAUSE = 0x1a, S_DELAY = 0x22,
       S_RESPAWN = 0x2a, S_TARGET = 0x32, S_MSG = 0x36, S_OTHER = 0x34, S_HOW = 0x3a, S_FLAGS = 0x3e };

/* Paint one record into the background: once, or tiled if +0x14 is set */
static void paint(uint32_t a)
{
    Rect all = { 0, 0, W, H };
    Sprite s = load_sprite(v16(a + 2));
    if (!(v32(a+0x4c) < W || v32(a+0x50) < H)) return;       /* small screen */
    int rx = v32(a+4), ry = v32(a+8), x = rx, y = ry;
    anchor(v32(a+0xc), &x, &y);
    if (!v32(a+0x14)) { blit(scenery, s.img, 0, x, y, all); return; }

    int mode = v32(a+0x1c), w = v32(a+0x20), h = v32(a+0x24);
    int sx = v32(a+0x30), sy = v32(a+0x34);
    int x2 = v32(a+0x3c), y2 = v32(a+0x40), jx = v32(a+0x44), jy = v32(a+0x48);
    anchor(v32(a+0x38), &x2, &y2);
    x2 += rx; y2 += ry;                                      /* far corner */
    int sw = w + x2 - x, sh = h + y2 - y, nx = 1, ny = 1;
    if (mode & 1) {
        if (sx > 0) nx = (sw - w) / sx + 1;
        if (sy > 0) ny = (sh - h) / sy + 1;
    } else if (mode & 2) {
        if (sx > 0) nx = (sw - w) / sx + 2;
        if (sy > 0) ny = (sh - h) / sy + 2;
        if (nx > 1) sx += (sw - nx*sx) / (nx - 1);
        if (ny > 1) sy += (sh - ny*sy) / (ny - 1);
        if (sx < v32(a+0x28)) sx = v32(a+0x28);
        if (sy < v32(a+0x2c)) sy = v32(a+0x2c);
    }
    if (sx < 1) sx = 1;
    for (int row = 0; row < ny; row++) {
        int cy = y + row*sy;
        if (mode & 4) {                                      /* leaf litter */
            for (int cx = x; cx <= x2 + jx/2; cx += sx)
                blit(scenery, s.img, 0, cx + between(0, jx) - jx/2,
                     cy + between(0, jy) - jy/2, all);
        } else
            for (int i = 0; i < nx; i++) blit(scenery, s.img, 0, x + i*sx, cy, all);
    }
}

/* actors flagged like this never move; the original paints them into the background */
static int is_scenery(uint32_t r) { return v32(r+0x14) || v32(r+0x10) == 1; }

static void build_scenery(void)
{
    int n = v32(VA_NSTATIC), na = v32(VA_NACTOR);
    if (n < 0 || n > 64 || na < 0 || na > 64) die("unexpected DLL version");
    for (int k = 0; k < n; k++) paint(VA_STATIC + k*0x54);
    for (int k = 0; k < na; k++)
        if (is_scenery(VA_ACTOR + k*0x9e)) paint(VA_ACTOR + k*0x9e);
}

/* ------------------------------------------------------------------- actors */

/* states, as numbered by the original */
enum { NEW = 0, BLOCKED = 1, DELAY = 2, PLAYING = 3, PAUSED = 4, RESPAWN = 5, OVER = 6 };
/* running timers */
enum { T_DELAY = 1, T_DUR = 2, T_COUNT = 4, T_PAUSE = 8, T_RESPAWN = 0x10 };
/* "wake me when the target ..." */
enum { MSG_HIT = 1, MSG_START = 2,    /* ... runs into something / appears */
       MSG_END = 4, MSG_LEFT = 8 };   /* ... finishes its script / leaves the screen */

typedef struct {
    Sprite spr;
    int id, px, py, anc, edge, w, h, flags, first, last;
    int step, state, timers, count;
    long t_wait, t_dur;
    int sent, npending, pending;          /* signals between animals */
    int x, y, frame;
    int seq_id, pos, len, frame_ms;
    long due;
    int dvis, dx0, dy0, dframe;           /* last drawn */
} Actor;

static Actor actors[64];
static int nactors, sound_on;
static int sound_fd[9];
static int sound_volume = 100;             /* percent */

static pid_t player;                     /* the aplay now running, if any */

static void stop_sound(void)
{
    if (player > 0) {
        kill(player, SIGTERM);
        waitpid(player, NULL, 0);
        player = 0;
    }
}

/* one sound at a time: a new one cuts off the old, as sndPlaySound does */
static void play_sound(int n)
{
    if (!sound_on || n < 1 || n > 8 || sound_fd[n] <= 0) return;
    stop_sound();
    player = fork();
    if (player == 0) {
        char path[64];
        snprintf(path, sizeof path, "/proc/self/fd/%d", sound_fd[n]);
        execlp("aplay", "aplay", "-q", path, (char *)NULL);
        fprintf(stderr, "dangerouscreatures95: cannot run aplay (install alsa-utils)\n");
        _exit(127);
    }
}

static int clamp16(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
static void put16(uint8_t *p, unsigned v) { p[0] = v; p[1] = v >> 8; }
static void put32(uint8_t *p, unsigned v) { put16(p, v); put16(p + 2, v >> 16); }

/* Return a WAV that aplay understands.  These sounds are plain
   PCM already; Microsoft ADPCM is decoded in case a copy differs. */
static uint8_t *playable_wave(const uint8_t *d, size_t len, size_t *outlen)
{
    static const int adapt[16] = { 230,230,230,230,307,409,512,614,
                                   768,614,512,409,307,230,230,230 };
    static const int c1[7] = { 256,512,0,192,240,460,392 };
    static const int c2[7] = { 0,-256,0,64,0,-208,-232 };
    const uint8_t *fmt = NULL, *data = NULL;
    size_t datalen = 0;
    if (len < 12 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) die("bad sound");
    for (size_t o = 12; o + 8 <= len; ) {
        size_t n = le32(d + o + 4);
        if (n > len - o - 8) n = len - o - 8;
        if (!memcmp(d + o, "fmt ", 4) && n >= 16) fmt = d + o + 8;
        if (!memcmp(d + o, "data", 4)) { data = d + o + 8; datalen = n; }
        o += 8 + n + (n & 1);
    }
    if (!fmt || !data) die("bad sound");
    int tag = fmt[0] | fmt[1] << 8;
    if (tag != 2) {                                          /* already PCM */
        uint8_t *copy = malloc(len);
        if (!copy) die("out of memory");
        memcpy(copy, d, len);
        *outlen = len;
        return copy;
    }
    int channels = fmt[2] | fmt[3] << 8, block = fmt[12] | fmt[13] << 8;
    unsigned rate = le32(fmt + 4);
    if (channels < 1 || channels > 2 || block < 7*channels) die("unsupported sound format");
    uint8_t *out = malloc(44 + datalen * 4 + 64);
    if (!out) die("out of memory");
    size_t n = 44;
    for (size_t o = 0; o + 7*channels <= datalen; o += block) {
        const uint8_t *b = data + o;
        size_t blen = datalen - o < (size_t)block ? datalen - o : (size_t)block;
        int pred[2], delta[2], s1[2], s2[2];
        for (int c = 0; c < channels; c++) {
            const uint8_t *p = b + channels + 2*c;
            pred[c] = b[c] > 6 ? 6 : b[c];
            delta[c] = (int16_t)(p[0] | p[1] << 8);
            s1[c] = (int16_t)(p[2*channels] | p[2*channels+1] << 8);
            s2[c] = (int16_t)(p[4*channels] | p[4*channels+1] << 8);
        }
        for (int c = 0; c < channels; c++) { put16(out + n, s2[c]); n += 2; }
        for (int c = 0; c < channels; c++) { put16(out + n, s1[c]); n += 2; }
        int c = 0;
        for (size_t i = 14*channels; i < blen * 2; i++) {     /* nibbles */
            int nib = i & 1 ? b[i/2] & 15 : b[i/2] >> 4;
            int v = (s1[c] * c1[pred[c]] + s2[c] * c2[pred[c]]) / 256;
            v = clamp16(v + (nib < 8 ? nib : nib - 16) * delta[c]);
            s2[c] = s1[c]; s1[c] = v;
            delta[c] = adapt[nib] * delta[c] / 256;
            if (delta[c] < 16) delta[c] = 16;
            put16(out + n, v); n += 2;
            c = (c + 1) % channels;
        }
    }
    memcpy(out, "RIFF", 4); put32(out + 4, n - 8);
    memcpy(out + 8, "WAVEfmt ", 8); put32(out + 16, 16);
    put16(out + 20, 1); put16(out + 22, channels);
    put32(out + 24, rate); put32(out + 28, rate * 2 * channels);
    put16(out + 32, 2 * channels); put16(out + 34, 16);
    memcpy(out + 36, "data", 4); put32(out + 40, n - 44);
    *outlen = n;
    return out;
}

/* Turn a PCM WAV (8 or 16 bit) down to sound_volume percent, in place. */
static void apply_volume(uint8_t *w, size_t len)
{
    int bits = 0;
    for (size_t o = 12; o + 8 <= len; ) {
        size_t n = le32(w + o + 4);
        if (n > len - o - 8) n = len - o - 8;
        uint8_t *p = w + o + 8;
        if (!memcmp(w + o, "fmt ", 4) && n >= 16) bits = p[14] | p[15] << 8;
        if (!memcmp(w + o, "data", 4)) {
            if (bits == 8)                                   /* unsigned */
                for (size_t i = 0; i < n; i++) p[i] = 128 + (p[i] - 128) * sound_volume / 100;
            else if (bits == 16)
                for (size_t i = 0; i + 1 < n; i += 2)
                    put16(p + i, (int16_t)(p[i] | p[i+1] << 8) * sound_volume / 100);
        }
        o += 8 + n + (n & 1);
    }
}

static void load_sounds(void)
{
    for (int i = 1; i <= 1; i++) {
        size_t len, n;
        const uint8_t *d = resource(-1, i, &len);
        uint8_t *wav = playable_wave(d, len, &n);
        apply_volume(wav, n);
        sound_fd[i] = memfd_create("dangerouscreatures95-wave", 0);
        if (sound_fd[i] < 0 || write(sound_fd[i], wav, n) != (ssize_t)n) sound_fd[i] = 0;
        free(wav);
    }
}

static void apply_entry(Actor *a, long now)
{
    size_t len;
    const uint8_t *d = resource(300, a->seq_id, &len);
    if ((size_t)(4 + 8*(a->pos+1)) > len) die("bad sequence");
    const uint8_t *e = d + 4 + 8*a->pos;
    a->x += (int16_t)(e[0] | e[1] << 8);
    a->y += (int16_t)(e[2] | e[3] << 8);
    int frame = e[4] | e[5] << 8;
    if (frame != 0xffff) a->frame = frame;
    play_sound(e[6] | e[7] << 8);
    a->due = now + a->frame_ms;
}

static void place(Actor *a, int at_edge)
{
    a->x = a->px; a->y = a->py;
    anchor(a->anc, &a->x, &a->y);
    if (at_edge) {
        if (a->edge == 6) a->y = -a->h;
        if (a->edge == 7) a->x = W;
        if (a->edge == 8) a->y = H;
        if (a->edge == 9) a->x = -a->w;
    }
}

/* which side of the screen the sprite has left by, or 0 */
static int off_screen(const Actor *a)
{
    int out = 0;
    if (a->x >= W) out = 7;
    if (a->y >= H) out = 8;
    if (a->x + a->w < 0) out = 9;
    if (a->y + a->h < 0) out = 6;
    return out;
}

static uint32_t step_va(const Actor *a) { return VA_STEP + a->step*0x40; }

/* a sprite is only on screen while its actor is playing */
static void release(Actor *t, int msg, long now);
static long millis(void);

static void set_state(Actor *a, int state)
{
    if (state == PLAYING && (a->state == NEW || a->state == BLOCKED || a->state == DELAY || a->state == OVER))
        release(a, MSG_START, millis());
    if (state == PLAYING && (a->state == NEW || a->state == BLOCKED || a->state == DELAY))
        place(a, a->flags & 0x800);
    a->state = state;
}

static void start_timer(Actor *a, int kind, uint32_t range, long now)
{
    int n = between(v32(range), v32(range + 4));
    if (kind == T_COUNT) a->count = n;
    else if (kind == T_DUR) a->t_dur = now + TICK * n;
    else a->t_wait = now + TICK * n;
    a->timers |= kind;
}

static int timer_fired(Actor *a, long now)
{
    if (a->timers & (T_DELAY | T_PAUSE | T_RESPAWN)) {
        if (now < a->t_wait) return 0;
        a->timers &= ~(T_DELAY | T_PAUSE | T_RESPAWN);
        return 1;
    }
    if ((a->timers & T_COUNT) && a->count <= 0) { a->timers &= ~T_COUNT; return 1; }
    if ((a->timers & T_DUR) && now >= a->t_dur) { a->timers &= ~T_DUR; return 1; }
    return 0;
}

static Actor *actor_by_id(int id)
{
    for (int i = 0; i < nactors; i++) if (actors[i].id == id) return &actors[i];
    return NULL;
}

static void advance(Actor *a, long now);

static void run_step(Actor *a, long now)
{
    uint32_t s = step_va(a);
    int how = v16(s + S_HOW), msg = v32(s + S_MSG);
    a->sent = 0;
    a->timers = 0;

    if (v32(s + S_TYPE) != 2) {
        Actor *t = msg ? actor_by_id(v16(s + S_TARGET)) : NULL;
        if (t) {                                  /* wait for another animal */
            t->npending++;
            t->pending |= msg;
            a->sent = msg;
            set_state(a, BLOCKED);
        } else if (how & 1) {
            start_timer(a, T_DELAY, s + S_DELAY, now);
            set_state(a, DELAY);
        } else
            advance(a, now);
        return;
    }

    int idx = v32(s + S_SEQ);
    if (idx < 0) die("bad script");
    size_t len;
    if (idx < a->spr.nseq) a->seq_id = a->spr.seq[idx];
    else if (!a->seq_id) a->seq_id = a->spr.seq[0];
    const uint8_t *d = resource(300, a->seq_id, &len);
    a->frame_ms = d[0] | d[1] << 8;
    a->len = d[2] | d[3] << 8;
    if (a->len < 1 || a->frame_ms < 1) die("bad sequence");
    a->pos = 0;
    set_state(a, PLAYING);
    if (how & 2) start_timer(a, T_DUR, s + S_DUR, now);
    else if (how & 4) start_timer(a, T_COUNT, s + S_COUNT, now);
    else if (msg) {                          /* animate until the signal comes */
        Actor *t = actor_by_id(v16(s + S_TARGET));
        if (t) { t->npending++; t->pending |= msg; a->sent = msg; }
    }
    a->flags = (a->flags & ~0x7c0) | (v16(s + S_FLAGS) & 0x7c0);
    apply_entry(a, now);
}

/* target t did msg: let every animal waiting for that carry on */
static void release(Actor *t, int msg, long now)
{
    Actor *waiting[64];
    int n = 0;
    if (t->npending <= 0 || !(t->pending & msg)) return;
    for (int i = 0; i < nactors; i++)
        if ((actors[i].sent & msg) && v16(step_va(&actors[i]) + S_TARGET) == t->id)
            waiting[n++] = &actors[i];
    if (!n) { t->pending &= ~msg; return; }
    for (int i = 0; i < n; i++) {
        if (--t->npending <= 0) t->npending = t->pending = 0;
        waiting[i]->sent = 0;
        advance(waiting[i], now);
    }
}

/* start a script (or start it over) */
static void restart(Actor *a, long now)
{
    a->step = a->first;
    if (a->first <= 0) return;
    int waits = v32(step_va(a) + S_TYPE) == 0 && v32(step_va(a) + S_MSG) != 0;
    if (a->state == NEW && (a->flags & 4) && waits) {
        advance(a, now);                 /* this one starts the relay */
        return;
    }
    if (a->state == OVER) {
        if (!(a->flags & 0x4000)) {
            if (!waits) return;
        } else
            while (a->step < a->last && v32(step_va(a) + S_TYPE) == 0) a->step++;
    }
    run_step(a, now);
}

static void advance(Actor *a, long now)
{
    if (++a->step > a->last) {
        a->step = a->last;
        release(a, MSG_END, now);
        a->sent = 0;
        a->timers = 0;
        set_state(a, OVER);
        restart(a, now);
    } else
        run_step(a, now);
}

static void respawn(Actor *a, long now)
{
    set_state(a, PLAYING);
    a->due = now + a->frame_ms;
    if (a->flags & 0x2000)
        place(a, a->flags & 0x1000);
    else {                                    /* wrap to the opposite side */
        int out = off_screen(a);
        if (out == 6) a->y = H;
        if (out == 7) a->x = -a->w;
        if (out == 8) a->y = -a->h;
        if (out == 9) a->x = W;
    }
    if (a->flags & 0x400) advance(a, now);
}

/* a pass through the sequence has finished (and any pause after it) */
static void pass_done(Actor *a, long now)
{
    if (a->flags & 0x100) place(a, a->flags & 0x1000);
    if (a->timers & T_COUNT) a->count--;
    if (a->flags & 0x80) { advance(a, now); return; }
    set_state(a, PLAYING);
    if (a->timers && timer_fired(a, now)) advance(a, now);
}

/* where an object is now: a moving sprite, or a fixed waypoint in the tables */
static int object_rect(int id, Rect *r)
{
    Actor *a = actor_by_id(id);
    if (a) { *r = (Rect){ a->x, a->y, a->x + a->w, a->y + a->h }; return 1; }
    int na = v32(VA_NACTOR), n = v32(VA_NSTATIC);
    for (int k = 0; k < na + n; k++) {
        uint32_t o = k < na ? VA_ACTOR + k*0x9e : VA_STATIC + (k - na)*0x54;
        if (v16(o) != id) continue;
        int x = v32(o+4), y = v32(o+8);
        anchor(v32(o+0xc), &x, &y);
        *r = (Rect){ x, y, x + v32(o+0x20), y + v32(o+0x24) };
        return 1;
    }
    return 0;
}

/* wake whoever waits for sprite t to run into something */
static void check_overlaps(Actor *t, long now)
{
    Actor *hit[64];
    int n = 0, listening = 0;
    for (int i = 0; i < nactors; i++) {
        Actor *w = &actors[i];
        uint32_t s = step_va(w);
        if (!(w->sent & MSG_HIT) || v16(s + S_TARGET) != t->id) continue;
        listening++;
        Rect o;
        if (object_rect(v16(s + S_OTHER), &o) && t->x < o.x1 && o.x0 < t->x + t->w
            && t->y < o.y1 && o.y0 < t->y + t->h)
            hit[n++] = w;
    }
    if (!listening) t->pending &= ~MSG_HIT;
    for (int i = 0; i < n; i++) {
        if (--t->npending <= 0) t->npending = t->pending = 0;
        hit[i]->sent = 0;
        advance(hit[i], now);
    }
}

static void tick(Actor *a, long now)
{
    if (a->state == PLAYING && a->npending > 0 && (a->pending & MSG_HIT)) check_overlaps(a, now);
    if (a->timers && timer_fired(a, now)) {
        if (a->state == PAUSED) pass_done(a, now);
        else if (a->state == RESPAWN) respawn(a, now);
        else advance(a, now);
    }
    if (a->state != PLAYING || now < a->due) return;

    if (++a->pos >= a->len) {
        a->pos = 0;
        if (a->flags & 0x40) {                /* hide for a while between passes */
            start_timer(a, T_PAUSE, step_va(a) + S_PAUSE, now);
            set_state(a, PAUSED);
        } else
            pass_done(a, now);
        if (a->state != PLAYING || a->pos) return;
        if (now < a->due) return;
    }
    long prev = a->due;
    int x = a->x, y = a->y;
    apply_entry(a, now);
    /* keep the original pace despite our polling interval */
    if (now - prev < 100) a->due = prev + a->frame_ms;

    /* gone once it is outside and not on its way back in */
    int dx = a->x - x, dy = a->y - y;
    if ((a->x >= W && dx >= 0) || (a->x + a->w < 0 && dx <= 0) ||
        (a->y >= H && dy >= 0) || (a->y + a->h < 0 && dy <= 0)) {
        release(a, MSG_LEFT, now);
        if (a->flags & 0x200) {
            start_timer(a, T_RESPAWN, step_va(a) + S_RESPAWN, now);
            set_state(a, RESPAWN);
        } else
            respawn(a, now);
    }
}

static void build_actors(long now)
{
    int n = v32(VA_NACTOR);
    if (n < 0 || n > 64) die("unexpected DLL version");
    nactors = 0;
    for (int k = 0; k < n; k++) {
        uint32_t r = VA_ACTOR + k*0x9e;
        if (!(v32(r+0x4c) < W || v32(r+0x50) < H)) continue;     /* small screen */
        if (is_scenery(r)) continue;
        Actor *a = &actors[nactors++];
        memset(a, 0, sizeof *a);
        a->id = v16(r);
        a->spr = load_sprite(v16(r + 2));
        a->anc = v32(r+0xc);
        a->w = v32(r+0x20); a->h = v32(r+0x24);
        a->flags = v16(r+0x54);
        a->px = v32(r+0x56); a->py = v32(r+0x5a);
        a->edge = v32(r+0x5e);
        int script = v32(r+0x62);
        if (script < 0 || script >= NSCRIPT) die("bad script number");
        a->first = v32(VA_SCRIPT + 8*script);
        a->last = v32(VA_SCRIPT + 8*script + 4);
        if (a->first < 0 || a->last >= NSTEP || a->first > a->last) die("bad script");
        place(a, a->flags & 0x800);
    }
    /* the table order is also the drawing order */
    for (int i = 0; i < nactors; i++) restart(&actors[i], now);
}

/* Recompose one rectangle of the scene, back to front */
static void compose(Rect c)
{
    for (int y = c.y0; y < c.y1; y++)
        memcpy(canvas + (size_t)y*W + c.x0, scenery + (size_t)y*W + c.x0, (size_t)(c.x1 - c.x0)*4);
    for (int i = 0; i < nactors; i++) {
        const Actor *a = &actors[i];
        if (a->state == PLAYING) blit(canvas, a->spr.img, a->frame, a->x, a->y, c);
    }
}

/* --------------------------------------------------------------------- main */

static volatile sig_atomic_t quit;
static void on_signal(int sig) { (void)sig; quit = 1; }

static long millis(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000L + t.tv_nsec / 1000000;
}

static void load_dll(const char *path)
{
    char buf[4096];
    const char *home = getenv("HOME");
    if (!path) path = getenv("DANGEROUS_DLL");
    if (!path) {
        snprintf(buf, sizeof buf, "%s/.local/share/xscreensaver-dangerouscreatures/DangerousCreatures.dll", home ? home : "");
        if (access(buf, R_OK)) snprintf(buf, sizeof buf, "/usr/local/share/xscreensaver-dangerouscreatures/DangerousCreatures.dll");
        path = buf;
    }
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); die("cannot open Dangerous Creatures.dll (use -dll PATH)"); }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    if (n < 4096 || n > 8 << 20 || !(dll = malloc(n)) || fread(dll, 1, n, f) != (size_t)n)
        die("cannot read DLL");
    fclose(f);
    dll_len = n;
    if (dll[0] != 'M' || dll[1] != 'Z') die("not a Windows DLL");
    /* the table addresses above belong to this exact build */
    if (n != 299008) die("unsupported Dangerous Creatures.dll (expected the 299,008-byte Plus! 95 file)");
}

static uint32_t channel(uint32_t v8, unsigned long mask)
{
    if (!mask) return 0;
    int shift = 0, width = 0;
    while (!(mask >> shift & 1)) shift++;
    while (mask >> (shift + width) & 1) width++;
    return (width >= 8 ? v8 << (width - 8) : v8 >> (8 - width)) << shift;
}

/* Where the scene lands in the window, and for each window column and row
   which two scene pixels to mix.  Pixels stay sharp: blending happens only
   across the boundary between two source pixels. */
typedef struct { int a, b, f; } Tap;
static struct { int x, y, w, h; double rx, ry; Tap *col, *row; } view;

static Tap *make_taps(int dst, int src, double r)
{
    Tap *t = malloc((size_t)dst * sizeof *t);
    if (!t) die("out of memory");
    for (int i = 0; i < dst; i++) {
        double s = (i + 0.5) / r - 0.5;
        int a = s < 0 ? -1 : (int)s;
        double f = (s - a - 0.5) * (r > 1 ? r : 1) + 0.5;
        f = f < 0 ? 0 : f > 1 ? 1 : f;
        t[i].a = a < 0 ? 0 : a;
        t[i].b = a + 1 < src ? a + 1 : src - 1;
        t[i].f = f * 256;
    }
    return t;
}

static uint32_t mix(uint32_t p, uint32_t q, int f)
{
    uint32_t rb = ((p & 0xff00ff) * (256 - f) + (q & 0xff00ff) * f) >> 8 & 0xff00ff;
    uint32_t g  = ((p & 0x00ff00) * (256 - f) + (q & 0x00ff00) * f) >> 8 & 0x00ff00;
    return rb | g;
}

/* scale one scene rectangle into the XImage and send it */
static void present(Display *d, Window win, GC gc, XImage *img, Rect c,
                    const uint32_t lut[3][256])
{
    /* one scene pixel of margin, since blending reaches the neighbours */
    int x0 = (c.x0 - 1) * view.rx, y0 = (c.y0 - 1) * view.ry;
    int x1 = (c.x1 + 1) * view.rx + 1, y1 = (c.y1 + 1) * view.ry + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > view.w) x1 = view.w;
    if (y1 > view.h) y1 = view.h;
    if (x0 >= x1 || y0 >= y1) return;
    for (int y = y0; y < y1; y++) {
        Tap v = view.row[y];
        const uint32_t *top = canvas + (size_t)v.a*W, *bot = canvas + (size_t)v.b*W;
        for (int x = x0; x < x1; x++) {
            Tap h = view.col[x];
            uint32_t p = mix(mix(top[h.a], top[h.b], h.f), mix(bot[h.a], bot[h.b], h.f), v.f);
            XPutPixel(img, x, y, lut[0][p >> 16 & 255] | lut[1][p >> 8 & 255] | lut[2][p & 255]);
        }
    }
    XPutImage(d, win, gc, img, x0, y0, view.x + x0, view.y + y0, x1 - x0, y1 - y0);
}

int main(int argc, char **argv)
{
    const char *path = NULL, *env = getenv("XSCREENSAVER_WINDOW");
    Window win = 0;
    int root = 0, own = 0, seed_set = 0, keep_aspect = 0;
    int res_w = 1366, res_h = 768;            /* 0 = the window's own size */
    unsigned seed = 0;

    for (int i = 1; i < argc; i++) {
        const char *o = argv[i];
        if (o[0] == '-' && o[1] == '-') o++;                    /* --x same as -x */
        const char *arg = i + 1 < argc ? argv[i+1] : NULL;
        if (!strcmp(o, "-root")) root = 1;
        else if (!strcmp(o, "-window")) own = 1;
        else if (!strcmp(o, "-sound")) sound_on = 1;
        else if (!strcmp(o, "-no-sound")) sound_on = 0;
        else if (!strcmp(o, "-dll") && arg) path = argv[++i];
        else if (!strcmp(o, "-volume") && arg) {
            sound_volume = atoi(argv[++i]);
            sound_volume = sound_volume < 0 ? 0 : sound_volume > 100 ? 100 : sound_volume;
        }
        else if (!strcmp(o, "-keep-aspect")) keep_aspect = 1;
        else if (!strcmp(o, "-scale") && arg) i++;      /* old option, ignored */
        else if (!strcmp(o, "-res") && arg) {
            i++;
            if (!strcmp(arg, "native")) res_w = res_h = 0;
            else if (sscanf(arg, "%dx%d", &res_w, &res_h) != 2 || res_w < 64 || res_h < 64
                     || res_w > 8192 || res_h > 8192) die("bad -res (use WIDTHxHEIGHT or native)");
        }
        else if (!strcmp(o, "-seed") && arg) seed = strtoul(argv[++i], 0, 0), seed_set = 1;
        else if (!strcmp(o, "-window-id") && arg) win = strtoul(argv[++i], 0, 0);
        else {
            fprintf(stderr, "usage: dangerouscreatures95 [-root | -window | -window-id ID] [-dll FILE]\n"
                            "                 [-res WxH|native] [-keep-aspect] [-sound] [-volume 0-100] [-seed N]\n");
            return 1;
        }
    }
    load_dll(path);

    Display *d = XOpenDisplay(NULL);
    if (!d) die("cannot open display");
    if (!win && !own && env && *env) win = strtoul(env, 0, 0);
    if (!win && root) win = DefaultRootWindow(d);
    int made = !win;
    Atom del = XInternAtom(d, "WM_DELETE_WINDOW", False);
    if (made) {
        win = XCreateSimpleWindow(d, DefaultRootWindow(d), 0, 0, 800, 600, 0, 0, 0);
        XStoreName(d, win, "Dangerous Creatures");
        XSetWMProtocols(d, win, &del, 1);
        XSelectInput(d, win, StructureNotifyMask | ExposureMask | KeyPressMask);
        XMapWindow(d, win);
    } else
        XSelectInput(d, win, StructureNotifyMask | ExposureMask);
    GC gc = XCreateGC(d, win, 0, NULL);

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    srand(seed_set ? seed : (unsigned)(time(NULL) ^ getpid()));
    if (sound_on) load_sounds();

    XImage *img = NULL;
    uint32_t lut[3][256];
    int ww = 0, wh = 0;

    while (!quit) {
        int exposed = 0;
        while (XPending(d)) {
            XEvent e;
            XNextEvent(d, &e);
            if (e.type == Expose) exposed = 1;
            if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == del) quit = 1;
            if (e.type == DestroyNotify && e.xdestroywindow.window == win) { stop_sound(); return 0; }
            if (e.type == KeyPress) {
                KeySym k = XLookupKeysym(&e.xkey, 0);
                if (k == XK_q || k == XK_Escape) quit = 1;
            }
        }

        XWindowAttributes wa;
        if (!XGetWindowAttributes(d, win, &wa)) break;
        if (player > 0 && waitpid(player, NULL, WNOHANG) == player) player = 0;
        long now = millis();
        if (wa.width != ww || wa.height != wh) {                /* (re)build */
            ww = wa.width; wh = wa.height;
            W = res_w ? res_w : ww;
            H = res_h ? res_h : wh;
            view.w = ww; view.h = wh;
            if (keep_aspect) {
                if ((long)ww * H > (long)wh * W) view.w = (long)wh * W / H;
                else view.h = (long)ww * H / W;
                if (view.w < 1) view.w = 1;
                if (view.h < 1) view.h = 1;
            }
            view.x = (ww - view.w) / 2;
            view.y = (wh - view.h) / 2;
            view.rx = (double)view.w / W;
            view.ry = (double)view.h / H;
            free(view.col); free(view.row);
            view.col = make_taps(view.w, W, view.rx);
            view.row = make_taps(view.h, H, view.ry);
            XSetForeground(d, gc, BlackPixel(d, DefaultScreen(d)));
            free(canvas); free(scenery);
            canvas = malloc((size_t)W*H*4);
            scenery = calloc((size_t)W*H, 4);
            if (!canvas || !scenery) die("out of memory");
            if (img) XDestroyImage(img);
            img = XCreateImage(d, wa.visual, wa.depth, ZPixmap, 0, NULL, view.w, view.h, 32, 0);
            if (!img || !(img->data = malloc((size_t)img->bytes_per_line * img->height)))
                die("cannot create image");
            for (int v = 0; v < 256; v++) {
                lut[0][v] = channel(v, wa.visual->red_mask);
                lut[1][v] = channel(v, wa.visual->green_mask);
                lut[2][v] = channel(v, wa.visual->blue_mask);
            }
            build_scenery();
            build_actors(now);
            exposed = 1;
        }

        Rect full = { 0, 0, W, H };
        for (int i = 0; i < nactors; i++) tick(&actors[i], now);
        if (exposed) {
            XFillRectangle(d, win, gc, 0, 0, ww, wh);
            compose(full);
            present(d, win, gc, img, full, lut);
        }
        for (int i = 0; i < nactors; i++) {
            Actor *a = &actors[i];
            int vis = a->state == PLAYING;
            if (!exposed && (vis != a->dvis ||
                             (vis && (a->x != a->dx0 || a->y != a->dy0 || a->frame != a->dframe)))) {
                /* redraw where it was, then where it is */
                Rect list[2] = {
                    { a->dx0, a->dy0, a->dx0 + a->spr.img->w, a->dy0 + a->spr.img->h },
                    { a->x, a->y, a->x + a->spr.img->w, a->y + a->spr.img->h } };
                int use[2] = { a->dvis, vis };
                for (int r = 0; r < 2; r++) {
                    Rect q = list[r];
                    if (!use[r]) continue;
                    if (q.x0 < 0) q.x0 = 0;
                    if (q.y0 < 0) q.y0 = 0;
                    if (q.x1 > W) q.x1 = W;
                    if (q.y1 > H) q.y1 = H;
                    if (q.x0 < q.x1 && q.y0 < q.y1) {
                        compose(q);
                        present(d, win, gc, img, q, lut);
                    }
                }
            }
            a->dvis = vis; a->dx0 = a->x; a->dy0 = a->y; a->dframe = a->frame;
        }
        XFlush(d);
        usleep(20000);
    }
    stop_sound();
    XCloseDisplay(d);
    return 0;
}
