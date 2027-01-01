#ifndef RAW_BLACK_H
#define RAW_BLACK_H

// Black level measurement from the masked left border of the raw frame.
// Kept free of CHDK dependencies so it can be unit tested on the host.
//
// The left columns are masked on these sensors. We do not use the masked top
// rows because they read high, so samples are taken below the active-area top:
// 16 columns x 128 row pairs spread down the frame, 4096 samples total.
// The span skips the last two rows to keep each y/y+1 pair inside the frame.

#define RAW_BLACK_LEVEL_X0      4
#define RAW_BLACK_LEVEL_COLS    16
#define RAW_BLACK_LEVEL_PAIRS   128

typedef unsigned short (*raw_black_pixel_fn)(void *ctx, int x, int y);

typedef struct
{
    int x0;
    int cols;
    int pairs;
    int y0;
    int span;
} raw_black_geometry;

// Mean of all border samples plus the means of the four 2x2 CFA positions,
// indexed row-major like DNG BlackLevel with BlackLevelRepeatDim 2x2:
// 0 = (even y, even x), 1 = (even y, odd x), 2 = (odd y, even x),
// 3 = (odd y, odd x). For an RGGB frame at an even origin these are R, G1, G2, B.
// Other CFA phases keep this raw-pixel ordering so DNG can write it directly.
typedef struct
{
    int mean;
    int channels[4];
} raw_black_result;

static inline raw_black_geometry raw_black_geometry_init(int active_y1, int raw_rows)
{
    raw_black_geometry g;
    g.x0 = RAW_BLACK_LEVEL_X0;
    g.cols = RAW_BLACK_LEVEL_COLS;
    g.pairs = RAW_BLACK_LEVEL_PAIRS;
    g.y0 = active_y1;
    g.span = raw_rows - active_y1 - 2;
    return g;
}

// Same 16 columns x 128 row pairs as before, all channels mixed plus per-channel.
// y is aligned down to an even row so y and y+1 are the two rows of a CFA pair.
// Per-channel counts are kept explicitly in case a future geometry has odd cols.
static inline raw_black_result raw_black_border_measure(const raw_black_geometry *g, raw_black_pixel_fn get, void *ctx)
{
    int sums[4] = {0, 0, 0, 0};
    int counts[4] = {0, 0, 0, 0};
    int sum = 0;
    int p, x, i;
    for (p = 0; p < g->pairs; p++)
    {
        int y = (g->y0 + p * g->span / g->pairs) & ~1;
        for (x = g->x0; x < g->x0 + g->cols; x++)
        {
            int v0 = get(ctx, x, y);
            int v1 = get(ctx, x, y + 1);
            int c0 = ((y & 1) << 1) | (x & 1);
            int c1 = (((y + 1) & 1) << 1) | (x & 1);
            sum += v0 + v1;
            sums[c0] += v0;
            sums[c1] += v1;
            counts[c0]++;
            counts[c1]++;
        }
    }
    raw_black_result r;
    int n = 2 * g->cols * g->pairs;
    r.mean = (sum + n / 2) / n;
    for (i = 0; i < 4; i++)
        r.channels[i] = counts[i] ? (sums[i] + counts[i] / 2) / counts[i] : 0;
    return r;
}

// Rounded mean of the same 16 columns x 128 row pairs as before, all channels mixed.
static inline int raw_black_border_mean(const raw_black_geometry *g, raw_black_pixel_fn get, void *ctx)
{
    return raw_black_border_measure(g, get, ctx).mean;
}

#endif
