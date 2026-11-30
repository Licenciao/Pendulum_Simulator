#include "telemetry.h"
#include <math.h>
#include <string.h>

static void push_history(Telemetry *tm, const Estado *s_now, const Parametros *p)
{
    const double rad2deg = 180.0 / M_PI;
    int idx = tm->hist_head;
    tm->hist_t[idx] = (float)tm->t;
    tm->hist_E[idx] = (float)tm->E_now;
    tm->hist_T[idx] = (float)tm->T_now;
    tm->hist_V[idx] = (float)tm->V_now;

    double e_clamped = (tm->energy_err_pct > 1e-16) ? tm->energy_err_pct : 1e-16;
    double tr_clamped = (tm->traj_err_deg > 1e-12) ? tm->traj_err_deg : 1e-12;
    tm->hist_log_err_E[idx]    = (float)log10(e_clamped);
    tm->hist_log_err_traj[idx] = (float)log10(tr_clamped);

    if (s_now && physics_estado_finito(s_now)) {
        double th1 = s_now->y[0] * rad2deg;
        double th2 = (p && p->joint2_locked) ? th1 : (s_now->y[2] * rad2deg);
        tm->hist_th1_deg[idx] = (float)th1;
        tm->hist_th2_deg[idx] = (float)th2;
    } else {
        tm->hist_th1_deg[idx] = (float)NAN;
        tm->hist_th2_deg[idx] = (float)NAN;
    }

    if (physics_estado_finito(&tm->y_ref)) {
        double rth1 = tm->y_ref.y[0] * rad2deg;
        double rth2 = (p && p->joint2_locked) ? rth1 : (tm->y_ref.y[2] * rad2deg);
        tm->hist_ref_th1_deg[idx] = (float)rth1;
        tm->hist_ref_th2_deg[idx] = (float)rth2;
    } else {
        tm->hist_ref_th1_deg[idx] = (float)NAN;
        tm->hist_ref_th2_deg[idx] = (float)NAN;
    }

    tm->hist_head = (tm->hist_head + 1) % TELEM_HIST_CAP;
    if (tm->hist_count < TELEM_HIST_CAP) {
        tm->hist_count++;
    }
}

void telemetry_init(Telemetry *tm, const Estado *s0, const Parametros *p)
{
    memset(tm, 0, sizeof(*tm));

    tm->T_now = physics_energia_cinetica(s0, p);
    tm->V_now = physics_energia_potencial_shift(s0, p);
    tm->E0    = tm->T_now + tm->V_now;
    tm->E_now = tm->E0;

    /* Anti-Goodhart (hallazgo Ultron U1): usar E0 real siempre que no sea reposo exacto */
    double e_scale = physics_escala_energia(p);
    if (tm->E0 > 1e-12) {
        tm->E_ref = tm->E0;
    } else {
        tm->E_ref = (e_scale > 1e-12) ? e_scale : 1.0;
    }

    tm->y_ref = *s0;

    /* Estado sombra para Benettin Lyapunov */
    tm->lyap_delta0    = 1e-9;
    tm->lyap_renorm_dt = 0.05;
    tm->y_shadow       = *s0;
    tm->y_shadow.y[0] += tm->lyap_delta0;
    if (p->joint2_locked) {
        tm->y_shadow.y[2] = tm->y_shadow.y[0];
    }

    /* Umbrales por defecto */
    tm->thresh_energy_pct = 1e-6;  /* < 10^-6 % segun especificacion */
    tm->thresh_traj_deg   = 1.0;   /* 1 grado de divergencia de trayectoria */
    tm->thresh_conv_rel   = 1e-4;  /* 0.01% de energia residual */
    tm->thresh_conv_deg   = 0.5;   /* 0.5 grados del equilibrio */
    tm->settling_window_s = 1.0;   /* 1.0 s continuo para confirmar convergencia */

    tm->t_valid_energy = -1.0;
    tm->t_valid_traj   = -1.0;
    tm->t_lyap_horizon = -1.0;
    tm->t_converged    = -1.0;

    tm->is_dissipative = (p->b1 > 0.0) || (p->b2 > 0.0 && (p->m2 > 1e-12 || p->joint2_locked));
    tm->health         = HEALTH_RELIABLE;
    tm->sample_period  = 0.02;

    push_history(tm, s0, p);
}

void telemetry_update(Telemetry *tm, const Estado *s_now, double dt,
                      const Parametros *p, IntegratorType type,
                      const StepDiagnostics *diag)
{
    if (!tm || !s_now || !p) return;

    tm->t += dt;
    tm->step_count++;
    if (diag) {
        tm->Q_dis_total  += diag->dissipated_step;
        tm->last_substeps = diag->substeps_used;
    }

    if (!physics_estado_finito(s_now)) {
        tm->had_nan = 1;
        tm->health  = HEALTH_CHAOTIC_LOST;
        return;
    }

    /* 1. Energia y deriva numerica */
    tm->T_now = physics_energia_cinetica(s_now, p);
    tm->V_now = physics_energia_potencial_shift(s_now, p);
    tm->E_now = tm->T_now + tm->V_now;

    double conserved_now = tm->is_dissipative ? (tm->E_now + tm->Q_dis_total) : tm->E_now;
    tm->energy_abs_err   = fabs(conserved_now - tm->E0);
    tm->energy_err_pct   = (tm->energy_abs_err / tm->E_ref) * 100.0;

    if (tm->energy_err_pct > tm->energy_err_pct_max) {
        tm->energy_err_pct_max = tm->energy_err_pct;
    }

    if (tm->t_valid_energy < 0.0 && tm->energy_err_pct > tm->thresh_energy_pct) {
        tm->t_valid_energy = tm->t;
    }

    /* 2. Gemelo de referencia (paso dt/2) */
    IntegratorType ref_type = (type == INTEG_EULER) ? INTEG_RK4 : INTEG_GL_IRK4;
    if (physics_estado_finito(&tm->y_ref)) {
        integrator_step(&tm->y_ref, 0.5 * dt, p, ref_type, NULL);
        integrator_step(&tm->y_ref, 0.5 * dt, p, ref_type, NULL);
    }

    if (physics_estado_finito(&tm->y_ref)) {
        double dth1 = fabs(s_now->y[0] - tm->y_ref.y[0]);
        double dth2 = p->joint2_locked ? dth1 : fabs(s_now->y[2] - tm->y_ref.y[2]);
        tm->traj_err_rad = (dth1 > dth2) ? dth1 : dth2;
        tm->traj_err_deg = tm->traj_err_rad * (180.0 / M_PI);

        double sum2 = 0.0;
        for (int i = 0; i < 4; i++) {
            double di = s_now->y[i] - tm->y_ref.y[i];
            sum2 += di * di;
        }
        tm->state_err_l2 = sqrt(sum2);

        if (!tm->seed_captured && tm->t >= 0.5) {
            tm->seed_err_est  = (tm->state_err_l2 > 1e-15) ? tm->state_err_l2 : 1e-15;
            tm->seed_captured = 1;
        }
        if (tm->t_valid_traj < 0.0 && tm->traj_err_deg > tm->thresh_traj_deg) {
            tm->t_valid_traj = tm->t;
        }
    }

    /* 3. Exponente maximo de Lyapunov (Benettin) */
    if (physics_estado_finito(&tm->y_shadow)) {
        integrator_step(&tm->y_shadow, dt, p, type, NULL);
        tm->lyap_accum_dt += dt;

        if (tm->lyap_accum_dt >= tm->lyap_renorm_dt - 1e-12) {
            double d2 = 0.0;
            for (int i = 0; i < 4; i++) {
                double di = tm->y_shadow.y[i] - s_now->y[i];
                d2 += di * di;
            }
            double dist = sqrt(d2);
            if (dist > 1e-15 && isfinite(dist)) {
                tm->lyap_sum  += log(dist / tm->lyap_delta0);
                tm->lyap_time += tm->lyap_accum_dt;
                tm->lambda_max = tm->lyap_sum / tm->lyap_time;

                double scale = tm->lyap_delta0 / dist;
                for (int i = 0; i < 4; i++) {
                    tm->y_shadow.y[i] = s_now->y[i] + scale * (tm->y_shadow.y[i] - s_now->y[i]);
                }
            }
            tm->lyap_accum_dt = 0.0;
        }
    }

    /* Estimacion predictiva del horizonte de Lyapunov (solo si lambda > 0.05 y conservativo) */
    if (!tm->is_dissipative && tm->lyap_time >= 1.0 && tm->lambda_max > 0.05) {
        double tau_rad = tm->thresh_traj_deg * (M_PI / 180.0);
        double seed    = tm->seed_captured ? tm->seed_err_est : 1e-12;
        if (seed < 1e-15) seed = 1e-15;
        if (tau_rad > seed) {
            tm->t_lyap_horizon = log(tau_rad / seed) / tm->lambda_max;
        } else {
            tm->t_lyap_horizon = 0.0;
        }
    } else {
        tm->t_lyap_horizon = -1.0;
    }

    /* 4. Deteccion de convergencia en regimen disipativo (con ventana de asentamiento U3) */
    if (tm->is_dissipative) {
        double e_th1 = fabs(physics_wrap_angle(s_now->y[0])) * (180.0 / M_PI);
        double e_th2 = p->joint2_locked ? e_th1 : fabs(physics_wrap_angle(s_now->y[2])) * (180.0 / M_PI);
        double max_ang_deg = (e_th1 > e_th2) ? e_th1 : e_th2;
        int inside_band = (tm->E_now < tm->thresh_conv_rel * tm->E_ref) &&
                          (max_ang_deg < tm->thresh_conv_deg);

        if (inside_band) {
            tm->conv_hold_timer += dt;
            if (tm->t_converged < 0.0 && tm->conv_hold_timer >= tm->settling_window_s) {
                tm->t_converged = tm->t - tm->settling_window_s;
                if (tm->t_converged < 0.0) tm->t_converged = 0.0;
            }
        } else {
            tm->conv_hold_timer = 0.0;
        }
    }

    /* 5. Estado de salud del modelo */
    if (tm->is_dissipative && tm->t_converged >= 0.0) {
        tm->health = HEALTH_CONVERGED;
    } else if (tm->traj_err_deg > 10.0 * tm->thresh_traj_deg || tm->energy_err_pct > 1e-2) {
        tm->health = HEALTH_CHAOTIC_LOST;
    } else if (tm->t_valid_traj >= 0.0 || tm->t_valid_energy >= 0.0) {
        tm->health = HEALTH_DEGRADED;
    } else {
        tm->health = HEALTH_RELIABLE;
    }

    /* 6. Muestreo para graficas */
    tm->sample_accum += dt;
    if (tm->sample_accum >= tm->sample_period - 1e-12) {
        tm->sample_accum -= tm->sample_period;
        push_history(tm, s_now, p);
    }
}

const char *telemetry_health_label(ModelHealth h)
{
    switch (h) {
        case HEALTH_RELIABLE:     return "CONFIABLE";
        case HEALTH_DEGRADED:     return "DEGRADACION DETECTABLE";
        case HEALTH_CHAOTIC_LOST: return "NO PREDICTIVO / BASURA ALTA";
        case HEALTH_CONVERGED:    return "CONVERGIDO AL EQUILIBRIO";
        default:                  return "DESCONOCIDO";
    }
}
