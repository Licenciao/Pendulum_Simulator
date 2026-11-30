#ifndef PENDULO_TELEMETRY_H
#define PENDULO_TELEMETRY_H

#include "physics.h"
#include "integrators.h"

/* ============================================================================
 * telemetry.h — Telemetria en tiempo real de basura numerica, horizonte de
 *               validez (Lyapunov + gemelo de referencia) y convergencia.
 * ============================================================================ */

#define TELEM_HIST_CAP 1024

typedef enum {
    HEALTH_RELIABLE     = 0, /* Confiable: energia y trayectoria dentro de umbral */
    HEALTH_DEGRADED     = 1, /* Degradacion detectable en energia o trayectoria */
    HEALTH_CHAOTIC_LOST = 2, /* Basura/caos dominante: trayectoria no predictiva */
    HEALTH_CONVERGED    = 3  /* Regimen disipativo convergido al equilibrio */
} ModelHealth;

typedef struct {
    double t;
    long   step_count;

    /* Energia y balance disipativo */
    double E0;
    double E_ref;
    double E_now;
    double T_now;
    double V_now;
    double Q_dis_total;
    double energy_err_pct;      /* |E + Q_dis - E0| / E_ref * 100 (%) */
    double energy_err_pct_max;  /* Maximo historico (%) */
    double energy_abs_err;      /* |E + Q_dis - E0| (J) */

    /* Gemelo de referencia (paso dt/2) para medir basura de trayectoria */
    Estado y_ref;
    double traj_err_rad;        /* max(|th1-th1_ref|, |th2-th2_ref|) */
    double traj_err_deg;
    double state_err_l2;
    double seed_err_est;        /* Semilla de error estimada a t~0.5 s para Lyapunov */
    int    seed_captured;

    /* Exponente maximo de Lyapunov en tiempo real (metodo de Benettin) */
    Estado y_shadow;
    double lyap_delta0;         /* 1e-9 */
    double lyap_renorm_dt;      /* 0.05 s */
    double lyap_accum_dt;
    double lyap_sum;
    double lyap_time;
    double lambda_max;          /* 1/s */

    /* Umbrales configurables */
    double thresh_energy_pct;   /* Default: 1e-6 (%) */
    double thresh_traj_deg;     /* Default: 1.0 deg */
    double thresh_conv_rel;     /* Default: 1e-4 (0.01% de E_ref) */
    double thresh_conv_deg;     /* Default: 0.5 deg */
    double settling_window_s;   /* Default: 1.0 s */
    double conv_hold_timer;

    /* Tiempos criticos medidos / estimados */
    double t_valid_energy;      /* Primer t con energy_err_pct > thresh_energy_pct (-1 si sigue valido) */
    double t_valid_traj;        /* Primer t con traj_err_deg > thresh_traj_deg (-1 si sigue valido) */
    double t_lyap_horizon;      /* Estimacion predictiva (1/lambda)*ln(tau/seed), -1 si no caotico */
    double t_converged;         /* Tiempo de convergencia confirmado en regimen disipativo (-1 si no) */
    int    is_dissipative;
    int    last_substeps;
    int    had_nan;
    ModelHealth health;

    /* Ring buffers para graficas en vivo (submuestreados) */
    double sample_accum;
    double sample_period;       /* s entre muestras de grafica (default 0.02 s) */
    float  hist_t[TELEM_HIST_CAP];
    float  hist_E[TELEM_HIST_CAP];
    float  hist_T[TELEM_HIST_CAP];
    float  hist_V[TELEM_HIST_CAP];
    float  hist_log_err_E[TELEM_HIST_CAP];    /* log10(max(err_pct, 1e-16)) */
    float  hist_log_err_traj[TELEM_HIST_CAP]; /* log10(max(traj_deg, 1e-12)) */
    float  hist_th1_deg[TELEM_HIST_CAP];      /* Pendulo azul (masa 1, deg continuos) */
    float  hist_th2_deg[TELEM_HIST_CAP];      /* Pendulo rojo (masa 2, deg continuos) */
    float  hist_ref_th1_deg[TELEM_HIST_CAP];  /* Gemelo dt/2 (masa 1, deg continuos) */
    float  hist_ref_th2_deg[TELEM_HIST_CAP];  /* Gemelo dt/2 (masa 2, deg continuos) */
    int    hist_count;
    int    hist_head;
} Telemetry;

void telemetry_init(Telemetry *tm, const Estado *s0, const Parametros *p);

/* Actualiza telemetria tras avanzar `s_now` un paso `dt` con el integrador `type`. */
void telemetry_update(Telemetry *tm, const Estado *s_now, double dt,
                      const Parametros *p, IntegratorType type,
                      const StepDiagnostics *diag);

const char *telemetry_health_label(ModelHealth h);

#endif /* PENDULO_TELEMETRY_H */
