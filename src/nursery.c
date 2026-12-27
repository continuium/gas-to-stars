/* Star nursery physics: SPH gas with self-gravity that turns into stars, and a separate
 * planet run. Units are simulation units with G = 1. */
#include <math.h>
#include <stdint.h>

#define EXPORT(n) __attribute__((export_name(n)))
#define NGAS 1500U
#define NDISK 320U
#define H 0.09
#define CS2 0.04
#define DT 0.006
#define SOFT 0.035
#define ACC 0.06
#define RHOS 5.0
#define NMODES 14U
#define PI 3.14159265358979323846

/* All fields are doubles so JavaScript can read them as one Float64Array. */
typedef struct { double x, y, z, u, v, w, m, r, age; } body_t;
typedef struct { double x, y, u, v, m; } rock_t;

static body_t s_gas[NGAS], s_star[NGAS];
static rock_t s_disk[NDISK];
static uint32_t s_ngas, s_nstar, s_ndisk, s_rng = 1U;

static double frand(void)
{
    s_rng ^= s_rng << 13U; s_rng ^= s_rng >> 17U; s_rng ^= s_rng << 5U;
    return (double)s_rng / 4294967296.0;
}

/* A uniform ball of gas stirred by random swirls. No star positions are chosen. */
EXPORT("reset") void cloud_reset(uint32_t seed)
{
    double k[NMODES][3], a[NMODES][3], phase[NMODES];
    s_rng = (seed != 0U) ? seed : 1U; s_nstar = 0U; s_ngas = 0U;
    for (uint32_t i = 0U; i < NMODES; i++) {
        double dot = 0.0, k2 = 1e-9;
        for (uint32_t c = 0U; c < 3U; c++) {
            k[i][c] = (frand() - 0.5) * 7.0; a[i][c] = frand() - 0.5;
            dot += a[i][c] * k[i][c]; k2 += k[i][c] * k[i][c];
        }
        for (uint32_t c = 0U; c < 3U; c++) { a[i][c] -= (dot / k2) * k[i][c]; } /* divergence-free */
        phase[i] = frand() * 7.0;
    }
    while (s_ngas < NGAS) {
        const double x = frand() * 2.0 - 1.0, y = frand() * 2.0 - 1.0, z = frand() * 2.0 - 1.0;
        if (x * x + y * y + z * z > 1.0) { continue; }
        body_t g = { x, y, z, 0.0, 0.0, 0.0, 1.0 / NGAS, 0.25, 0.0 };
        for (uint32_t i = 0U; i < NMODES; i++) {
            const double s = sin(k[i][0] * x + k[i][1] * y + k[i][2] * z + phase[i]) * 0.45;
            g.u += a[i][0] * s; g.v += a[i][1] * s; g.w += a[i][2] * s;
        }
        s_gas[s_ngas] = g; s_ngas++;
    }
}

static double dist2(const body_t *a, const body_t *b)
{
    const double dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;
    return dx * dx + dy * dy + dz * dz;
}

/* Momentum-conserving merge of gas into a star. */
static void eat(body_t *s, const body_t *g)
{
    const double m = s->m + g->m;
    s->x = (s->x * s->m + g->x * g->m) / m; s->y = (s->y * s->m + g->y * g->m) / m;
    s->z = (s->z * s->m + g->z * g->m) / m; s->u = (s->u * s->m + g->u * g->m) / m;
    s->v = (s->v * s->m + g->v * g->m) / m; s->w = (s->w * s->m + g->w * g->m) / m;
    s->m = m;
}

/* Returns 1 if the gas parcel was accreted or became a new star. */
static uint32_t consume(const body_t *g)
{
    uint32_t isolated = 1U;
    for (uint32_t i = 0U; i < s_nstar; i++) {
        body_t *s = &s_star[i];
        const double d = dist2(g, s);
        const double du = g->u - s->u, dv = g->v - s->v, dw = g->w - s->w;
        if ((d < ACC * ACC) && (du * du + dv * dv + dw * dw < 2.0 * (s->m + g->m) / sqrt(d + SOFT * SOFT))) {
            eat(s, g);
            return 1U;
        }
    }
    if (g->r <= RHOS) { return 0U; }
    for (uint32_t i = 0U; i < s_nstar; i++) {
        if (dist2(g, &s_star[i]) <= 4.0 * ACC * ACC) { isolated = 0U; }
    }
    if (isolated == 0U) { return 0U; }
    s_star[s_nstar] = *g; s_star[s_nstar].age = 0.0; s_nstar++;
    return 1U;
}

EXPORT("step") void cloud_step(void)
{
    static body_t *all[NGAS * 2U];
    static double ax[NGAS * 2U], ay[NGAS * 2U], az[NGAS * 2U], nr[NGAS * 2U];
    const double h2 = H * H, norm = 315.0 / (64.0 * PI * pow(H, 9.0)), grad = 45.0 / (PI * pow(H, 6.0));
    const uint32_t ng = s_ngas, n = s_ngas + s_nstar;
    for (uint32_t i = 0U; i < n; i++) {
        all[i] = (i < ng) ? &s_gas[i] : &s_star[i - ng];
        ax[i] = 0.0; ay[i] = 0.0; az[i] = 0.0; nr[i] = all[i]->m * norm * h2 * h2 * h2;
    }
    for (uint32_t i = 0U; i < n; i++) {
        const body_t *p = all[i];
        for (uint32_t j = i + 1U; j < n; j++) {
            const body_t *q = all[j];
            const double dx = q->x - p->x, dy = q->y - p->y, dz = q->z - p->z, r2 = dx * dx + dy * dy + dz * dz;
            const double s = r2 + SOFT * SOFT, f = 1.0 / (s * sqrt(s));
            double fp = f * q->m, fq = f * p->m;
            if ((r2 < h2) && (j < ng)) { /* both gas: density, pressure, viscosity */
                const double d = h2 - r2, w = norm * d * d * d;
                nr[i] += q->m * w; nr[j] += p->m * w;
                const double r = sqrt(r2) + 1e-6;
                const double appr = ((q->u - p->u) * dx + (q->v - p->v) * dy + (q->w - p->w) * dz) / r;
                const double visc = (appr < 0.0) ? -appr * 0.5 / fmax(p->r + q->r, 0.4) : 0.0;
                const double pres = CS2 * (1.0 / fmax(p->r, 0.2) + 1.0 / fmax(q->r, 0.2)) + visc;
                const double k = pres * grad * (H - r) * (H - r) / r;
                fp -= k * q->m; fq -= k * p->m;
            }
            ax[i] += dx * fp; ay[i] += dy * fp; az[i] += dz * fp;
            ax[j] -= dx * fq; ay[j] -= dy * fq; az[j] -= dz * fq;
        }
    }
    for (uint32_t i = 0U; i < n; i++) {
        body_t *p = all[i];
        p->u += ax[i] * DT; p->v += ay[i] * DT; p->w += az[i] * DT;
        p->x += p->u * DT; p->y += p->v * DT; p->z += p->w * DT;
        p->r = nr[i];
    }
    for (uint32_t i = 0U; i < s_nstar; i++) { s_star[i].age += DT; }
    uint32_t kept = 0U;
    for (uint32_t i = 0U; i < ng; i++) {
        if (consume(&s_gas[i]) == 0U) { s_gas[kept] = s_gas[i]; kept++; }
    }
    s_ngas = kept;
}

/* Planet run: a set-up ring of small bodies around a unit mass. */
EXPORT("disk") void disk_make(void)
{
    for (uint32_t i = 0U; i < NDISK; i++) {
        const double r = 0.5 + 1.5 * frand(), a = frand() * 7.0;
        const double v = sqrt(1.0 / r) * (1.0 + (frand() - 0.5) * 0.03);
        s_disk[i] = (rock_t){ r * cos(a), r * sin(a), -v * sin(a), v * cos(a), 4e-6 };
    }
    s_ndisk = NDISK;
}

EXPORT("disk_step") void disk_step(void)
{
    const double dt = 0.02;
    for (uint32_t i = 0U; i < s_ndisk; i++) {
        rock_t *p = &s_disk[i];
        const double h = hypot(p->x, p->y), d = h * h * h;
        p->u -= p->x / d * dt; p->v -= p->y / d * dt;
    }
    for (uint32_t i = 0U; i < s_ndisk; i++) {
        rock_t *p = &s_disk[i];
        if (p->m == 0.0) { continue; }
        for (uint32_t j = i + 1U; j < s_ndisk; j++) {
            rock_t *q = &s_disk[j];
            if (q->m == 0.0) { continue; }
            const double dx = q->x - p->x, dy = q->y - p->y, r2 = dx * dx + dy * dy;
            const double touch = 0.9 * (cbrt(p->m) + cbrt(q->m));
            if (r2 < touch * touch) { /* merge */
                const double m = p->m + q->m;
                p->x = (p->x * p->m + q->x * q->m) / m; p->y = (p->y * p->m + q->y * q->m) / m;
                p->u = (p->u * p->m + q->u * q->m) / m; p->v = (p->v * p->m + q->v * q->m) / m;
                p->m = m; q->m = 0.0;
            } else {
                const double f = dt / pow(r2 + 0.001, 1.5);
                p->u += dx * f * q->m; p->v += dy * f * q->m;
                q->u -= dx * f * p->m; q->v -= dy * f * p->m;
            }
        }
    }
    uint32_t kept = 0U;
    for (uint32_t i = 0U; i < s_ndisk; i++) {
        const double h = hypot(s_disk[i].x, s_disk[i].y);
        if ((s_disk[i].m != 0.0) && (h < 5.0) && (h > 0.15)) { s_disk[kept] = s_disk[i]; kept++; }
    }
    s_ndisk = kept;
    for (uint32_t i = 0U; i < kept; i++) { s_disk[i].x += s_disk[i].u * dt; s_disk[i].y += s_disk[i].v * dt; }
}

EXPORT("gas") const body_t *gas_ptr(void) { return s_gas; }
EXPORT("gas_count") uint32_t gas_count(void) { return s_ngas; }
EXPORT("stars") const body_t *star_ptr(void) { return s_star; }
EXPORT("star_count") uint32_t star_count(void) { return s_nstar; }
EXPORT("rocks") const rock_t *rock_ptr(void) { return s_disk; }
EXPORT("rock_count") uint32_t rock_count(void) { return s_ndisk; }
