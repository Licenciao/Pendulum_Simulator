#include "integrators.h"
#include <math.h>
#include <string.h>

static const double MASS_EPS = 1e-12;
static const double LEN_EPS  = 1e-12;

const char *integrator_name(IntegratorType type)
{
    switch (type) {
        case INTEG_EULER:   return "Euler Explicito (O1)";
        case INTEG_RK4:     return "Runge-Kutta 4 (O4)";
        case INTEG_GL_IRK4: return "Gauss-Legendre IRK4 (Simplectico)";
        default:            return "Desconocido";
    }
}

static void enforce_lock(Estado *s, const Parametros *p)
{
    if (p->joint2_locked) {
        s->y[2] = s->y[0];
        s->y[3] = s->y[1];
    }
}

static int step_euler_single(Estado *s, double dt, const Parametros *p, double *dQ)
{
    double k1[4];
    physics_derivadas(s, k1, p);
    *dQ = dt * physics_potencia_disipada(s, p);
    for (int i = 0; i < 4; i++) {
        s->y[i] += dt * k1[i];
    }
    enforce_lock(s, p);
    return physics_estado_finito(s) ? 0 : -1;
}

static int step_rk4_single(Estado *s, double dt, const Parametros *p, double *dQ)
{
    double k1[4], k2[4], k3[4], k4[4];
    Estado tmp;

    physics_derivadas(s, k1, p);
    double P1 = physics_potencia_disipada(s, p);

    for (int i = 0; i < 4; i++) tmp.y[i] = s->y[i] + 0.5 * dt * k1[i];
    physics_derivadas(&tmp, k2, p);
    double P2 = physics_potencia_disipada(&tmp, p);

    for (int i = 0; i < 4; i++) tmp.y[i] = s->y[i] + 0.5 * dt * k2[i];
    physics_derivadas(&tmp, k3, p);
    double P3 = physics_potencia_disipada(&tmp, p);

    for (int i = 0; i < 4; i++) tmp.y[i] = s->y[i] + dt * k3[i];
    physics_derivadas(&tmp, k4, p);
    double P4 = physics_potencia_disipada(&tmp, p);

    for (int i = 0; i < 4; i++) {
        s->y[i] += (dt / 6.0) * (k1[i] + 2.0 * k2[i] + 2.0 * k3[i] + k4[i]);
    }
    *dQ = (dt / 6.0) * (P1 + 2.0 * P2 + 2.0 * P3 + P4);

    enforce_lock(s, p);
    return physics_estado_finito(s) ? 0 : -1;
}

/* Gauss-Legendre 2-etapas en coordenadas canonicas (q, p):
 * estrictamente simplectico y reversible en el tiempo para Hamiltoniano no separable. */
static int step_gl_irk4_canonical_rec(double qp[4], double dt, const Parametros *p,
                                      int depth, int *substeps)
{
    const double s3_6 = 0.28867513459481288225; /* sqrt(3)/6 */
    const double a11 = 0.25;
    const double a12 = 0.25 - s3_6;
    const double a21 = 0.25 + s3_6;
    const double a22 = 0.25;

    double k1[4], k2[4], k1_new[4], k2_new[4];
    double y1[4], y2[4];

    /* Estimacion inicial */
    physics_derivadas_hamilton(qp, k1, p);
    memcpy(k2, k1, sizeof(k2));

    int ok = 0;
    for (int iter = 0; iter < 28; iter++) {
        for (int i = 0; i < 4; i++) {
            y1[i] = qp[i] + dt * (a11 * k1[i] + a12 * k2[i]);
            y2[i] = qp[i] + dt * (a21 * k1[i] + a22 * k2[i]);
        }
        physics_derivadas_hamilton(y1, k1_new, p);
        physics_derivadas_hamilton(y2, k2_new, p);

        double max_diff = 0.0;
        for (int i = 0; i < 4; i++) {
            double d1 = fabs(k1_new[i] - k1[i]);
            double d2 = fabs(k2_new[i] - k2[i]);
            if (d1 > max_diff) max_diff = d1;
            if (d2 > max_diff) max_diff = d2;
            k1[i] = k1_new[i];
            k2[i] = k2_new[i];
        }

        if (!isfinite(max_diff)) {
            ok = 0;
            break;
        }
        if (max_diff < 1e-13) {
            ok = 1;
            break;
        }
    }

    if (!ok) {
        if (depth >= 4) return -1;
        if (step_gl_irk4_canonical_rec(qp, 0.5 * dt, p, depth + 1, substeps) != 0) return -1;
        return step_gl_irk4_canonical_rec(qp, 0.5 * dt, p, depth + 1, substeps);
    }

    for (int i = 0; i < 4; i++) {
        qp[i] += 0.5 * dt * (k1[i] + k2[i]);
        if (!isfinite(qp[i])) return -1;
    }
    (*substeps)++;
    return 0;
}

/* Gauss-Legendre 2-etapas en coordenadas de velocidad (para m2==0, bloqueado o con friccion). */
static int step_gl_irk4_velocity_rec(Estado *s, double dt, const Parametros *p,
                                     int depth, int *substeps, double *dQ)
{
    const double s3_6 = 0.28867513459481288225;
    const double a11 = 0.25;
    const double a12 = 0.25 - s3_6;
    const double a21 = 0.25 + s3_6;
    const double a22 = 0.25;

    double k1[4], k2[4], k1_new[4], k2_new[4];
    Estado Y1, Y2;

    physics_derivadas(s, k1, p);
    memcpy(k2, k1, sizeof(k2));

    int ok = 0;
    for (int iter = 0; iter < 28; iter++) {
        for (int i = 0; i < 4; i++) {
            Y1.y[i] = s->y[i] + dt * (a11 * k1[i] + a12 * k2[i]);
            Y2.y[i] = s->y[i] + dt * (a21 * k1[i] + a22 * k2[i]);
        }
        physics_derivadas(&Y1, k1_new, p);
        physics_derivadas(&Y2, k2_new, p);

        double max_diff = 0.0;
        for (int i = 0; i < 4; i++) {
            double d1 = fabs(k1_new[i] - k1[i]);
            double d2 = fabs(k2_new[i] - k2[i]);
            if (d1 > max_diff) max_diff = d1;
            if (d2 > max_diff) max_diff = d2;
            k1[i] = k1_new[i];
            k2[i] = k2_new[i];
        }

        if (!isfinite(max_diff)) {
            ok = 0;
            break;
        }
        if (max_diff < 1e-13) {
            ok = 1;
            break;
        }
    }

    if (!ok) {
        if (depth >= 4) return -1;
        double dQ1 = 0.0, dQ2 = 0.0;
        if (step_gl_irk4_velocity_rec(s, 0.5 * dt, p, depth + 1, substeps, &dQ1) != 0) return -1;
        if (step_gl_irk4_velocity_rec(s, 0.5 * dt, p, depth + 1, substeps, &dQ2) != 0) return -1;
        *dQ += dQ1 + dQ2;
        return 0;
    }

    for (int i = 0; i < 4; i++) {
        s->y[i] += 0.5 * dt * (k1[i] + k2[i]);
    }
    enforce_lock(s, p);

    /* Cuadratura Gauss-Legendre de 2 puntos (orden 4 exacto) para potencia disipada */
    double P1 = physics_potencia_disipada(&Y1, p);
    double P2 = physics_potencia_disipada(&Y2, p);
    *dQ += 0.5 * dt * (P1 + P2);

    (*substeps)++;
    return physics_estado_finito(s) ? 0 : -1;
}

int integrator_step(Estado *s, double dt, const Parametros *p,
                    IntegratorType type, StepDiagnostics *diag)
{
    StepDiagnostics local_diag = {1, 0, 0.0};

    if (!s || !p || !physics_params_valid(p) || !physics_estado_finito(s) ||
        !isfinite(dt) || dt <= 0.0) {
        if (diag) {
            diag->converged = 0;
            diag->substeps_used = 0;
            diag->dissipated_step = 0.0;
        }
        return -1;
    }

    /* Proteccion de rigidez para brazo corto L2 << L1 (modo libre) */
    int n_sub = 1;
    if (!p->joint2_locked && p->l2 > LEN_EPS) {
        double l_min = (p->l1 < p->l2) ? p->l1 : p->l2;
        double dt_crit = 0.05 * sqrt(l_min / p->g);
        if (dt_crit > 0.0 && dt > dt_crit) {
            double ratio = ceil(dt / dt_crit);
            if (ratio > 200.0) ratio = 200.0;
            n_sub = (int)ratio;
        }
    }

    const double h = dt / (double)n_sub;
    const int use_canonical_gl =
        (type == INTEG_GL_IRK4) &&
        (!p->joint2_locked) &&
        (p->m2 > MASS_EPS) &&
        (p->l2 > LEN_EPS) &&
        (p->b1 == 0.0 && p->b2 == 0.0);

    if (use_canonical_gl) {
        double qp[4];
        physics_to_canonical(s, qp, p);
        for (int k = 0; k < n_sub; k++) {
            if (step_gl_irk4_canonical_rec(qp, h, p, 0, &local_diag.substeps_used) != 0) {
                local_diag.converged = 0;
                if (diag) *diag = local_diag;
                return -1;
            }
        }
        physics_from_canonical(qp, s, p);
        if (!physics_estado_finito(s)) {
            local_diag.converged = 0;
            if (diag) *diag = local_diag;
            return -1;
        }
    } else {
        for (int k = 0; k < n_sub; k++) {
            double dQ_sub = 0.0;
            int rc = 0;
            if (type == INTEG_EULER) {
                rc = step_euler_single(s, h, p, &dQ_sub);
                local_diag.substeps_used++;
            } else if (type == INTEG_RK4) {
                rc = step_rk4_single(s, h, p, &dQ_sub);
                local_diag.substeps_used++;
            } else {
                rc = step_gl_irk4_velocity_rec(s, h, p, 0, &local_diag.substeps_used, &dQ_sub);
            }
            if (rc != 0) {
                local_diag.converged = 0;
                if (diag) *diag = local_diag;
                return -1;
            }
            local_diag.dissipated_step += dQ_sub;
        }
    }

    if (diag) *diag = local_diag;
    return 0;
}
