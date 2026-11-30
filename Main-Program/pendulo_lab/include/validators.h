#ifndef PENDULO_VALIDATORS_H
#define PENDULO_VALIDATORS_H

#include "physics.h"
#include "integrators.h"
#include "telemetry.h"

/* ============================================================================
 * validators.h — Subapartado de validacion fisica en tiempo real
 *
 * 1. VMODE_ENERGY        : Prueba de conservacion de energia (E = T + V, < 10^-6 %)
 * 2. VMODE_LIMIT_FFT     : Angulos pequenos (< 5 deg) + FFT Radix-2 vs modos normales
 *    VMODE_LIMIT_M2_ZERO : Masa inferior nula (m2 -> 0) vs T = 2*pi*sqrt(L1/g)
 *    VMODE_LIMIT_LOCKED  : Bloqueo 2a articulacion / L2 -> 0 vs pendulo fisico L1
 * 3. VMODE_REVERSIBILITY : Simetria y reversibilidad temporal (T_rev ida + vuelta)
 * ============================================================================ */

#define VAL_FFT_N          2048
#define VAL_REV_TRAIL_MAX  1024

typedef enum {
    VAL_IDLE    = 0,
    VAL_RUNNING = 1,
    VAL_PASS    = 2,
    VAL_WARN    = 3,
    VAL_FAIL    = 4
} ValStatus;

typedef enum {
    VMODE_NONE          = 0,
    VMODE_ENERGY        = 1,
    VMODE_LIMIT_FFT     = 2,
    VMODE_LIMIT_M2_ZERO = 3,
    VMODE_LIMIT_LOCKED  = 4,
    VMODE_REVERSIBILITY = 5
} ValidationMode;

typedef enum {
    REV_PHASE_IDLE     = 0,
    REV_PHASE_FORWARD  = 1,
    REV_PHASE_BACKWARD = 2,
    REV_PHASE_DONE     = 3
} RevPhase;

typedef struct {
    ValidationMode mode;
    ValStatus      status;
    char           summary[256];

    /* --- Validacion 2a: FFT en tiempo real --- */
    double fft_fs;                         /* 50 Hz */
    double fft_sample_accum;
    double fft_buf_th1[VAL_FFT_N];
    double fft_buf_th2[VAL_FFT_N];
    int    fft_count;
    int    fft_ready;
    float  fft_freqs[VAL_FFT_N / 2];
    float  fft_mag[VAL_FFT_N / 2];         /* Espectro normalizado [0, 1] */
    double f_minus_teor;
    double f_plus_teor;
    double f_peak1_sim;
    double f_peak2_sim;
    double fft_err1_pct;
    double fft_err2_pct;

    /* --- Validacion 2b y 2c: Medidor de periodo por cruces por cero --- */
    double prev_th1;
    double prev_t;
    int    has_prev_sample;
    double last_cross_t;
    int    cross_count;
    double period_sum;
    double period_sim;
    double period_ideal;     /* 2*pi*sqrt(L/g) */
    double period_exact_agm; /* Exacto con correccion eliptica de amplitud */
    double period_err_ideal_pct;
    double period_err_exact_pct;
    int    limit_locked_use_short_arm; /* 0 = articulacion bloqueada, 1 = brazo corto libre */

    /* --- Validacion 3: Reversibilidad temporal --- */
    double   rev_T;          /* Duracion fase ida (default 5.0 s) */
    long     rev_N_steps;    /* Conteo entero exacto (anti-asimetria U2) */
    long     rev_step_cur;
    RevPhase rev_phase;
    Estado   rev_y0;
    double   rev_err_theta;  /* ||Delta theta||_2 (rad) */
    double   rev_err_omega;  /* ||Delta omega||_2 (rad/s) */
    double   rev_err_total;  /* ||y_final - y0_inv||_2 */
    double   rev_fwd_x[VAL_REV_TRAIL_MAX];
    double   rev_fwd_y[VAL_REV_TRAIL_MAX];
    int      rev_fwd_count;
    double   rev_bwd_x[VAL_REV_TRAIL_MAX];
    double   rev_bwd_y[VAL_REV_TRAIL_MAX];
    int      rev_bwd_count;
    int      rev_trail_stride;
} ValidatorState;

void validator_init(ValidatorState *vs);

/* Configura parametros y estado inicial canonico para la prueba elegida. */
void validator_start(ValidatorState *vs, ValidationMode mode,
                     Parametros *p, Estado *s0, double dt,
                     double rev_T_opt, int short_arm_mode);

/* Actualiza el validador en cada paso dt (puede invertir velocidades en V3!).
 * Retorna 1 si la simulacion debe continuar, 0 si la prueba termino y debe pausar. */
int validator_step_update(ValidatorState *vs, Estado *s, double t, double dt,
                          const Parametros *p, const Telemetry *tm);

/* FFT Radix-2 real (Cooley-Tukey) con ventana de Hann, expuesta tambien para pruebas. */
void validator_compute_fft_hann(const double *signal, int n, double fs,
                                float *out_freqs, float *out_mag);

const char *validator_status_label(ValStatus st);

#endif /* PENDULO_VALIDATORS_H */
