#include "physics.h"
#include <float.h>

static const double MASS_EPS = 1e-12;
static const double LEN_EPS  = 1e-12;

int physics_params_valid(const Parametros *p)
{
    if (!p) return 0;
    if (!isfinite(p->l1) || !isfinite(p->l2) ||
        !isfinite(p->m1) || !isfinite(p->m2) ||
        !isfinite(p->g)  || !isfinite(p->b1) || !isfinite(p->b2)) {
        return 0;
    }
    if (p->l1 <= LEN_EPS) return 0;
    if (!p->joint2_locked && p->l2 <= LEN_EPS) return 0;
    if (p->joint2_locked && p->l2 < 0.0) return 0;
    if (p->m1 <= MASS_EPS) return 0;
    if (p->m2 < 0.0) return 0;
    if (p->g <= 0.0) return 0;
    if (p->b1 < 0.0 || p->b2 < 0.0) return 0;
    return 1;
}

int physics_estado_finito(const Estado *s)
{
    if (!s) return 0;
    return isfinite(s->y[0]) && isfinite(s->y[1]) &&
           isfinite(s->y[2]) && isfinite(s->y[3]);
}

double physics_wrap_angle(double theta)
{
    double r = fmod(theta + M_PI, 2.0 * M_PI);
    if (r <= 0.0) r += 2.0 * M_PI;
    return r - M_PI;
}

void physics_derivadas(const Estado *s, double dy[4], const Parametros *p)
{
    const double th1 = s->y[0];
    const double om1 = s->y[1];
    const double th2 = s->y[2];
    const double om2 = s->y[3];

    if (p->joint2_locked) {
        /* Pendulo fisico compuesto rigido: theta2 == theta1, omega2 == omega1 */
        const double l12  = p->l1 + p->l2;
        const double I_eq = p->m1 * p->l1 * p->l1 + p->m2 * l12 * l12;
        const double S_eq = p->g * (p->m1 * p->l1 + p->m2 * l12);
        const double alpha = (-S_eq * sin(th1) - (p->b1 + p->b2) * om1) / I_eq;

        dy[0] = om1;
        dy[1] = alpha;
        dy[2] = om1;
        dy[3] = alpha;
        return;
    }

    const double delta = th1 - th2;
    const double c = cos(delta);
    const double s_del = sin(delta);

    const double M = p->m1 + p->m2;
    const double D = p->m1 + p->m2 * s_del * s_del; /* >= m1 > 0 siempre */

    /* Si m2 ~ 0, el amortiguamiento sobre masa nula es fisicamente nulo */
    const double b2_eff = (p->m2 > MASS_EPS) ? p->b2 : 0.0;

    /* Ecuacion regularizada para alpha1 (sin dividir nunca por m2) */
    const double num1 =
        -p->m2 * p->l2 * s_del * om2 * om2
        -p->m2 * p->l1 * s_del * c * om1 * om1
        -M * p->g * sin(th1)
        +p->m2 * p->g * c * sin(th2)
        -(p->b1 * om1) / p->l1
        +(c * b2_eff * om2) / p->l2;

    const double alpha1 = num1 / (p->l1 * D);

    /* Ecuacion regularizada para alpha2 */
    double alpha2 =
        (p->l1 * s_del * om1 * om1 - p->g * sin(th2) - p->l1 * c * alpha1) / p->l2;

    if (p->m2 > MASS_EPS && b2_eff > 0.0) {
        alpha2 -= (b2_eff * om2) / (p->m2 * p->l2 * p->l2);
    }

    dy[0] = om1;
    dy[1] = alpha1;
    dy[2] = om2;
    dy[3] = alpha2;
}

void physics_to_canonical(const Estado *s, double qp[4], const Parametros *p)
{
    const double th1 = s->y[0];
    const double om1 = s->y[1];
    const double th2 = s->y[2];
    const double om2 = s->y[3];
    const double c = cos(th1 - th2);

    const double p1 = (p->m1 + p->m2) * p->l1 * p->l1 * om1
                      + p->m2 * p->l1 * p->l2 * c * om2;
    const double p2 = p->m2 * p->l1 * p->l2 * c * om1
                      + p->m2 * p->l2 * p->l2 * om2;

    qp[0] = th1;
    qp[1] = th2;
    qp[2] = p1;
    qp[3] = p2;
}

void physics_from_canonical(const double qp[4], Estado *s, const Parametros *p)
{
    const double th1 = qp[0];
    const double th2 = qp[1];
    const double p1  = qp[2];
    const double p2  = qp[3];

    const double delta = th1 - th2;
    const double c = cos(delta);
    const double s_del = sin(delta);
    const double D = p->m1 + p->m2 * s_del * s_del;

    const double om1 = (p->l2 * p1 - p->l1 * c * p2) /
                       (p->l1 * p->l1 * p->l2 * D);
    const double om2 = (-p->m2 * p->l2 * c * p1 + (p->m1 + p->m2) * p->l1 * p2) /
                       (p->m2 * p->l1 * p->l2 * p->l2 * D);

    s->y[0] = th1;
    s->y[1] = om1;
    s->y[2] = th2;
    s->y[3] = om2;
}

void physics_derivadas_hamilton(const double qp[4], double dqp[4], const Parametros *p)
{
    const double th1 = qp[0];
    const double th2 = qp[1];
    const double p1  = qp[2];
    const double p2  = qp[3];

    const double delta = th1 - th2;
    const double c = cos(delta);
    const double s_del = sin(delta);
    const double D = p->m1 + p->m2 * s_del * s_del;

    const double om1 = (p->l2 * p1 - p->l1 * c * p2) /
                       (p->l1 * p->l1 * p->l2 * D);
    const double om2 = (-p->m2 * p->l2 * c * p1 + (p->m1 + p->m2) * p->l1 * p2) /
                       (p->m2 * p->l1 * p->l2 * p->l2 * D);

    /* Por identidad de Legendre: -dH/dtheta_i|_p = +dL/dtheta_i|_omega */
    const double coupling = p->m2 * p->l1 * p->l2 * om1 * om2 * s_del;

    const double dp1 = -coupling - (p->m1 + p->m2) * p->g * p->l1 * sin(th1) - p->b1 * om1;
    const double dp2 = +coupling - p->m2 * p->g * p->l2 * sin(th2) - p->b2 * om2;

    dqp[0] = om1;
    dqp[1] = om2;
    dqp[2] = dp1;
    dqp[3] = dp2;
}

double physics_energia_cinetica(const Estado *s, const Parametros *p)
{
    const double th1 = s->y[0];
    const double om1 = s->y[1];
    const double th2 = p->joint2_locked ? th1 : s->y[2];
    const double om2 = p->joint2_locked ? om1 : s->y[3];

    return 0.5 * (p->m1 + p->m2) * p->l1 * p->l1 * om1 * om1
         + 0.5 * p->m2 * p->l2 * p->l2 * om2 * om2
         + p->m2 * p->l1 * p->l2 * om1 * om2 * cos(th1 - th2);
}

double physics_energia_potencial_shift(const Estado *s, const Parametros *p)
{
    const double th1 = s->y[0];
    const double th2 = p->joint2_locked ? th1 : s->y[2];

    /* 1 - cos(th) = 2 * sin^2(th/2): evita cancelacion catastrofica para angulos pequenos */
    const double s1 = sin(0.5 * th1);
    const double s2 = sin(0.5 * th2);

    return 2.0 * (p->m1 + p->m2) * p->g * p->l1 * s1 * s1
         + 2.0 * p->m2 * p->g * p->l2 * s2 * s2;
}

double physics_energia_total_shift(const Estado *s, const Parametros *p)
{
    return physics_energia_cinetica(s, p) + physics_energia_potencial_shift(s, p);
}

double physics_potencia_disipada(const Estado *s, const Parametros *p)
{
    const double om1 = s->y[1];
    const double om2 = p->joint2_locked ? om1 : s->y[3];
    const double b2_eff = (!p->joint2_locked && p->m2 <= MASS_EPS) ? 0.0 : p->b2;
    return p->b1 * om1 * om1 + b2_eff * om2 * om2;
}

double physics_escala_energia(const Parametros *p)
{
    return (p->m1 + p->m2) * p->g * p->l1 + p->m2 * p->g * p->l2;
}

void physics_posiciones_xy(const Estado *s, const Parametros *p,
                           double *x1, double *y1, double *x2, double *y2)
{
    const double th1 = s->y[0];
    const double th2 = p->joint2_locked ? th1 : s->y[2];

    const double px1 = p->l1 * sin(th1);
    const double py1 = -p->l1 * cos(th1);
    const double px2 = px1 + p->l2 * sin(th2);
    const double py2 = py1 - p->l2 * cos(th2);

    if (x1) *x1 = px1;
    if (y1) *y1 = py1;
    if (x2) *x2 = px2;
    if (y2) *y2 = py2;
}

void physics_modos_normales(const Parametros *p, double *f_minus, double *f_plus)
{
    if (!p || p->m1 <= MASS_EPS || p->l1 <= LEN_EPS || p->l2 <= LEN_EPS) {
        if (f_minus) *f_minus = 0.0;
        if (f_plus)  *f_plus  = 0.0;
        return;
    }

    const double M = p->m1 + p->m2;
    const double L = p->l1 + p->l2;
    const double B = M * L;
    double disc = B * B - 4.0 * p->m1 * M * p->l1 * p->l2;
    if (disc < 0.0) disc = 0.0;
    const double root = sqrt(disc);
    const double denom = 2.0 * p->m1 * p->l1 * p->l2;

    double w2_minus = p->g * (B - root) / denom;
    double w2_plus  = p->g * (B + root) / denom;
    if (w2_minus < 0.0) w2_minus = 0.0;
    if (w2_plus  < 0.0) w2_plus  = 0.0;

    if (f_minus) *f_minus = sqrt(w2_minus) / (2.0 * M_PI);
    if (f_plus)  *f_plus  = sqrt(w2_plus)  / (2.0 * M_PI);
}

double physics_longitud_efectiva_bloqueada(const Parametros *p)
{
    const double l12  = p->l1 + p->l2;
    const double I_eq = p->m1 * p->l1 * p->l1 + p->m2 * l12 * l12;
    const double den  = p->m1 * p->l1 + p->m2 * l12;
    if (den <= LEN_EPS) return p->l1;
    return I_eq / den;
}

double physics_periodo_exacto_agm(double L_eff, double g, double theta0_rad)
{
    if (L_eff <= 0.0 || g <= 0.0) return 0.0;
    double th = fabs(physics_wrap_angle(theta0_rad));
    if (th >= M_PI - 1e-9) return INFINITY;

    /* T(theta0) = 2*pi*sqrt(L_eff/g) / AGM(1, cos(theta0/2)) */
    double a = 1.0;
    double b = cos(0.5 * th);
    for (int i = 0; i < 16; i++) {
        double an = 0.5 * (a + b);
        double bn = sqrt(a * b);
        a = an;
        b = bn;
        if (fabs(a - b) < 1e-15) break;
    }
    return (2.0 * M_PI * sqrt(L_eff / g)) / a;
}
