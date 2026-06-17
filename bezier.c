/*
 * bezier.c — Procedural image generator based on cubic Bezier curves
 * Outputs a PPM image to stdout:  ./bezier.exe > render.ppm
 *
 * Compile:  gcc -o bezier bezier.c -lm
 * Run:      ./bezier.exe > render.ppm
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* ------------------------------------------------------------------ */
/*  Data structures                                                     */
/* ------------------------------------------------------------------ */

/* 2-D point with floating-point precision */
typedef struct {
    double x;
    double y;
} Point;

/* Cubic Bezier curve defined by 4 control points */
typedef struct {
    Point p0;   /* start point          */
    Point p1;   /* first control point  */
    Point p2;   /* second control point */
    Point p3;   /* end point            */
} Curve;

/* Flat RGB image buffer */
typedef struct {
    int width;
    int height;
    unsigned char *pixels;  /* R,G,B ... row-major */
} Image;

/* ------------------------------------------------------------------ */
/*  Image utilities                                                     */
/* ------------------------------------------------------------------ */

Image *create_image(int width, int height)
{
    Image *img = (Image *)malloc(sizeof(Image));
    if (!img) { fprintf(stderr, "malloc failed\n"); exit(1); }
    img->width  = width;
    img->height = height;
    img->pixels = (unsigned char *)malloc(width * height * 3);
    if (!img->pixels) { fprintf(stderr, "malloc failed\n"); exit(1); }
    return img;
}

void free_image(Image *img)
{
    free(img->pixels);
    free(img);
}

void fill_background(Image *img, unsigned char r, unsigned char g, unsigned char b)
{
    int total = img->width * img->height * 3;
    int i;
    for (i = 0; i < total; i += 3) {
        img->pixels[i]     = r;
        img->pixels[i + 1] = g;
        img->pixels[i + 2] = b;
    }
}

void draw_pixel(Image *img, int x, int y,
                unsigned char r, unsigned char g, unsigned char b)
{
    if (x < 0 || x >= img->width || y < 0 || y >= img->height) return;
    int idx = (y * img->width + x) * 3;
    img->pixels[idx]     = r;
    img->pixels[idx + 1] = g;
    img->pixels[idx + 2] = b;
}

/* Draw a filled circle of given radius — gives curves a visible thickness */
void draw_thick_point(Image *img, int cx, int cy, int radius,
                      unsigned char r, unsigned char g, unsigned char b)
{
    int dx, dy;
    for (dy = -radius; dy <= radius; dy++) {
        for (dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius) {
                draw_pixel(img, cx + dx, cy + dy, r, g, b);
            }
        }
    }
}

/* Write image to stdout as binary PPM (P6) */
void write_ppm(const Image *img)
{
    int i;
    printf("P6\n%d %d\n255\n", img->width, img->height);
    for (i = 0; i < img->width * img->height * 3; i++) {
        putchar(img->pixels[i]);
    }
}

/* ------------------------------------------------------------------ */
/*  Bezier computation                                                  */
/* ------------------------------------------------------------------ */

/*
 * Cubic Bezier formula (Bernstein basis, degree 3):
 *   B(t) = (1-t)^3 * P0
 *         + 3*(1-t)^2*t * P1
 *         + 3*(1-t)*t^2 * P2
 *         + t^3 * P3
 *   for t in [0, 1]
 */
Point bezier_point(const Curve *c, double t)
{
    double mt  = 1.0 - t;
    double mt2 = mt * mt;
    double mt3 = mt2 * mt;
    double t2  = t * t;
    double t3  = t2 * t;

    Point p;
    p.x = mt3       * c->p0.x
        + 3*mt2*t   * c->p1.x
        + 3*mt*t2   * c->p2.x
        + t3        * c->p3.x;

    p.y = mt3       * c->p0.y
        + 3*mt2*t   * c->p1.y
        + 3*mt*t2   * c->p2.y
        + t3        * c->p3.y;

    return p;
}

/*
 * Rasterise a single Bezier curve by sampling `steps` times.
 * Each sample is painted as a circle of the given `thickness` radius.
 */
void draw_curve(Image *img, const Curve *c,
                unsigned char r, unsigned char g, unsigned char b,
                int steps, int thickness)
{
    int i;
    for (i = 0; i <= steps; i++) {
        double t = (double)i / (double)steps;
        Point p  = bezier_point(c, t);
        draw_thick_point(img, (int)round(p.x), (int)round(p.y),
                         thickness, r, g, b);
    }
}

/* ------------------------------------------------------------------ */
/*  Main — scene definition                                             */
/* ------------------------------------------------------------------ */

int main(void)
{
    const int WIDTH     = 800;
    const int HEIGHT    = 600;
    const int STEPS     = 5000;   /* sampling resolution — higher = smoother */
    const int THICKNESS = 3;      /* line thickness in pixels                */

    /* --- Create canvas --- */
    Image *img = create_image(WIDTH, HEIGHT);

    /* Background: deep dark-navy  #0F0F1E */
    fill_background(img, 15, 15, 30);

    /* --------------------------------------------------------------- *
     *  Curve 1 — wide sweeping arc                                    *
     *  Colour: cyan  (#00DCFF)                                        *
     * --------------------------------------------------------------- */
    Curve c1;
    c1.p0 = (Point){ 50,  500 };
    c1.p1 = (Point){ 150, 50  };
    c1.p2 = (Point){ 650, 80  };
    c1.p3 = (Point){ 750, 520 };
    draw_curve(img, &c1, 0, 220, 255, STEPS, THICKNESS);

    /* --------------------------------------------------------------- *
     *  Curve 2 — reverse spiral crossing the first curve             *
     *  Colour: magenta-pink  (#FF50B4)                               *
     * --------------------------------------------------------------- */
    Curve c2;
    c2.p0 = (Point){ 750, 100 };
    c2.p1 = (Point){ 300, 550 };
    c2.p2 = (Point){ 200, 50  };
    c2.p3 = (Point){ 50,  480 };
    draw_curve(img, &c2, 255, 80, 180, STEPS, THICKNESS);

    /* --------------------------------------------------------------- *
     *  Curve 3 — S-bend through the centre                           *
     *  Colour: soft green  (#78FF78)                                  *
     * --------------------------------------------------------------- */
    Curve c3;
    c3.p0 = (Point){ 100, 300 };
    c3.p1 = (Point){ 350, 50  };
    c3.p2 = (Point){ 450, 550 };
    c3.p3 = (Point){ 700, 300 };
    draw_curve(img, &c3, 120, 255, 120, STEPS, THICKNESS);

    /* --------------------------------------------------------------- *
     *  Curve 4 — tight loop at the bottom                            *
     *  Colour: warm orange  (#FF9932)                                 *
     * --------------------------------------------------------------- */
    Curve c4;
    c4.p0 = (Point){ 200, 560 };
    c4.p1 = (Point){ 400, 380 };
    c4.p2 = (Point){ 420, 380 };
    c4.p3 = (Point){ 600, 560 };
    draw_curve(img, &c4, 255, 153, 50, STEPS, THICKNESS);

    /* --- Output --- */
    write_ppm(img);
    free_image(img);
    return 0;
}
