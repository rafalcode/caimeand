/* Courtsy of claude - but I did give it my bez2.c code.
 * in the beginning, the arrow was of concern
 *
 * CLAUDE:
 * Chained cubic Bézier "snake" curve.
 *
 * A cubic Bézier segment is defined by 4 points:
 *   P0 (start), P1 (ctrl1), P2 (ctrl2), P3 (end)
 *
 * cairo_curve_to(cr, x1,y1, x2,y2, x3,y3) draws from the current point
 * (P0) through control points (x1,y1) and (x2,y2) to endpoint (x3,y3).
 *
 * Smooth C1 join rule: reflect P2 of segment N through P3 to get
 * the P1 of segment N+1.  This keeps the tangent continuous.
 */

#include <cairo/cairo.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#define IW 800.
#define IH 480.

/* Number of cubic segments */
#define N_SEG 8

/* Helper: random double in [lo, hi] */
#define RAND_RANGE(lo, hi) ((lo) + ((double)rand()/RAND_MAX) * ((hi)-(lo)))

int main(int argc, char *argv[])
{
    srand(time(NULL));

    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, IW, IH);
    cairo_t *cr = cairo_create(surface);

    /* Background */
    cairo_rectangle(cr, 0, 0, IW, IH);
    cairo_set_source_rgba(cr, 0.05, 0.05, 0.1, 1.0);
    cairo_fill(cr);

    /* ------------------------------------------------------------------ *
     * Build N_SEG chained segments.                                        *
     *                                                                      *
     * Endpoints are evenly spaced across the image width, with a small    *
     * random vertical jitter so the snake doesn't just zigzag on a line.  *
     *                                                                      *
     * Control points:                                                      *
     *   cp2[i] is chosen randomly (large vertical swing → snake shape)    *
     *   cp1[i] is the reflection of cp2[i-1] through endpoint[i-1],       *
     *          giving a smooth C1 join.  For the very first segment cp1   *
     *          is chosen freely.                                           *
     * ------------------------------------------------------------------ */

    /* Endpoints: N_SEG+1 points evenly across width */
    double ex[N_SEG + 1], ey[N_SEG + 1];
    double step = IW / N_SEG;
    printf("Endpoints - ex and ey's:\n"); 
    for (int i = 0; i <= N_SEG; i++) {
        ex[i] = i * step;
        ey[i] = IH/2. + RAND_RANGE(-40, 40);   /* small jitter around mid */
        printf("(%2.2f,%2.2f) ", ex[i], ey[i]); 
    }
    printf("\n"); 

    /* Second control points for each segment (free choice, large swing) */
    double c2x[N_SEG], c2y[N_SEG];
    printf("ctlp2's - c2x and c2y's:\n"); 
    for (int i = 0; i < N_SEG; i++) {
        /* Place cp2 between the two endpoints horizontally,
         * but with a large random vertical excursion for the snake shape */
        c2x[i] = ex[i] + (ex[i+1] - ex[i]) * RAND_RANGE(0.55, 0.85);
        c2y[i] = RAND_RANGE(0.05 * IH, 0.95 * IH);
        printf("(%2.2f,%2.2f) ", c2x[i], c2y[i]); 
    }
    printf("\n"); 

    /* First control points: reflection of previous cp2 through previous endpoint */
    double c1x[N_SEG], c1y[N_SEG];
    /* First segment: choose freely (symmetric to cp2 for a gentle start) */
    c1x[0] = ex[0] + (ex[1] - ex[0]) * RAND_RANGE(0.15, 0.45);
    c1y[0] = RAND_RANGE(0.05 * IH, 0.95 * IH);
    /* Remaining: C1 reflection ensures smooth join */
    for (int i = 1; i < N_SEG; i++) {
        c1x[i] = 2*ex[i] - c2x[i-1];   /* reflect c2 of prev seg through endpoint */
        c1y[i] = 2*ey[i] - c2y[i-1];
    }
    printf("ctlp1's - c1x and c1y's:\n"); 
    for (int i = 0; i < N_SEG; i++)
        printf("(%2.2f,%2.2f) ", c1x[i], c1y[i]); 
    printf("\n"); 

    /* ---- Draw control-point scaffolding (optional, helps visualise) ---- */
    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 0.4, 0.4, 0.5, 0.5);
    for (int i = 0; i < N_SEG; i++) {
        /* Line from endpoint[i] to cp1[i] */
        cairo_move_to(cr, ex[i],  ey[i]);
        cairo_line_to(cr, c1x[i], c1y[i]);
        /* Line from endpoint[i+1] to cp2[i] */
        cairo_move_to(cr, ex[i+1], ey[i+1]);
        cairo_line_to(cr, c2x[i],  c2y[i]);
        cairo_stroke(cr);
        /* Control point dots */
        cairo_arc(cr, c1x[i], c1y[i], 4, 0, 2*M_PI); cairo_fill(cr);
        cairo_arc(cr, c2x[i], c2y[i], 4, 0, 2*M_PI); cairo_fill(cr);
    }
    /* Endpoint dots */
    cairo_set_source_rgba(cr, 0.9, 0.6, 0.2, 0.8);
    for (int i = 0; i <= N_SEG; i++) {
        cairo_arc(cr, ex[i], ey[i], 5, 0, 2*M_PI);
        cairo_fill(cr);
    }

    /* ---- Draw the chained curve ---- */
    cairo_set_source_rgba(cr, 0.4, 0.85, 0.55, 0.9);
    cairo_set_line_width(cr, 2);

    cairo_move_to(cr, ex[0], ey[0]);
    for (int i = 0; i < N_SEG; i++) {
        cairo_curve_to(cr,
            c1x[i], c1y[i],   /* cp1 */
            c2x[i], c2y[i],   /* cp2 */
            ex[i+1], ey[i+1]  /* next endpoint */
        );
    }
    cairo_stroke(cr);

    /* ---- Arrowhead at the final endpoint ---- */
    /* Tangent at t=1 of last segment = direction from cp2 to endpoint */
    double tdx = ex[N_SEG] - c2x[N_SEG-1];
    double tdy = ey[N_SEG] - c2y[N_SEG-1];
    double tlen = sqrt(tdx*tdx + tdy*tdy);
    if (tlen > 1e-10) { tdx /= tlen; tdy /= tlen; }

    double arrow_len = 22, arrow_width = 10;
    double px = -tdy, py = tdx;                     /* perpendicular        */
    double bx = ex[N_SEG] - tdx*arrow_len;
    double by = ey[N_SEG] - tdy*arrow_len;

    cairo_set_source_rgba(cr, 0.4, 0.85, 0.55, 0.9);
    cairo_new_path(cr);
    cairo_move_to(cr, ex[N_SEG], ey[N_SEG]);
    cairo_line_to(cr, bx + px*arrow_width, by + py*arrow_width);
    cairo_line_to(cr, bx - px*arrow_width, by - py*arrow_width);
    cairo_close_path(cr);
    cairo_fill(cr);

    cairo_destroy(cr);
    cairo_surface_write_to_png(surface, "snake.png");
    cairo_surface_destroy(surface);
    return 0;
}
