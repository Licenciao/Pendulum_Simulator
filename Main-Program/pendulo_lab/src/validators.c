#include "validators.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *validator_status_label(ValStatus st)
{
    switch (st) {
        case VAL_IDLE:    return "INACTIVO";
        case VAL_RUNNING: return "EJECUTANDO...";
        case VAL_PASS:    return "PASS";
        case VAL_WARN:    return "WARN";
        case VAL_FAIL:    return "FAIL";
        default:          return "?";
    }
}

void validator_init(ValidatorState *vs)
{
    memset(vs, 0, sizeof(*vs));
    vs->mode   = VMODE_NONE;
    vs->status = VAL_IDLE;
    vs->fft_fs = 50.0;
    vs->rev_T  = 5.0;
    snprintf(vs->summary, sizeof(vs->summary), "Selecciona una prueba para iniciar.");
}

/* ============================================================================
 * FFT Radix-2 iterativa (Cooley-Tukey) en C puro + ventana de Hann
 * ============================================================================ */
static void fft_radix2(double *re, double *im, int n)
{
    /* Permutacion bit-reversal */
    int j = 0;
    for (int i = 1; i < n; i++) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) {
            double tr = re[i]; re[i] = re[j]; re[j] = tr;
            double ti = im[i]; im[i] = im[j]; im[j] = ti;
        }
    }

    /* Mariposas */
    for (int len = 2; len <= n; len <<= 1) {
        double ang = -2.0 * M_PI / (double)len;
        double wlen_r = cos(ang);
        double wlen_i = sin(ang);
        for (int i = 0; i < n; i += len) {
            double wr = 1.0, wi = 0.0;
            int half = len >> 1;
            for (int k = 0; k < half; k++) {
                double ur = re[i + k];
                double ui = im[i + k];
                double vr = re[i + k + half] * wr - im[i + k + half] * wi;
                double vi = re[i + k + half] * wi + im[i + k + half] * wr;
                re[i + k]        = ur + vr;
                im[i + k]        = ui + vi;
                re[i + k + half] = ur - vr;
                im[i + k + half] = ui - vi;

                double next_wr = wr * wlen_r - wi * wlen_i;
                wi = wr * wlen_i + wi * wlen_r;
                wr = next_wr;
            }
        }
    }
}

void validator_compute_fft_hann(const double *signal, int n, double fs,
                                float *out_freqs, float *out_mag)
{
    double re[VAL_FFT_N];
    double im[VAL_FFT_N];

    if (n > VAL_FFT_N) n = VAL_FFT_N;

    /* Eliminar DC (media) y aplicar ventana de Hann */
    double mean = 0.0;
    for (int i = 0; i < n; i++) mean += signal[i];
    mean /= (double)n;

    for (int i = 0; i < n; i++) {
        double w = 0.5 * (1.0 - cos(2.0 * M_PI * (double)i / (double)(n - 1)));
        re[i] = (signal[i] - mean) * w;
        im[i] = 0.0;
    }

    fft_radix2(re, im, n);

    int half = n / 2;
    double max_m = 1e-15;
    double raw_mag[VAL_FFT_N / 2];
    for (int k = 0; k < half; k++) {
        raw_mag[k] = sqrt(re[k] * re[k] + im[k] * im[k]);
        if (k > 0 && raw_mag[k] > max_m) max_m = raw_mag[k];
    }

    for (int k = 0; k < half; k++) {
        out_freqs[k] = (float)((double)k * fs / (double)n);
        out_mag[k]   = (float)(raw_mag[k] / max_m);
    }
}

/* Encuentra los dos picos dominantes con interpolacion parabolica en log-magnitud */
static void find_two_fft_peaks(const float *mag, int half, double fs, int n,
                               double *f_low, double *f_high)
{
    int idx1 = -1, idx2 = -1;
    float best1 = 0.0f, best2 = 0.0f;

    /* Buscar maximos locales (evitar DC k=0,1 y Nyquist) */
    for (int k = 2; k < half - 2; k++) {
        if (mag[k] > mag[k - 1] && mag[k] >= mag[k + 1]) {
            if (mag[k] > best1) {
                best1 = mag[k];
                idx1  = k;
            }
        }
    }

    /* Segundo pico separado al menos 3 bins del primero */
    for (int k = 2; k < half - 2; k++) {
        if (abs(k - idx1) < 3) continue;
        if (mag[k] > mag[k - 1] && mag[k] >= mag[k + 1]) {
            if (mag[k] > best2) {
                best2 = mag[k];
                idx2  = k;
            }
        }
    }

    double f1 = 0.0, f2 = 0.0;
    int idxs[2] = {idx1, idx2};
    double freqs[2] = {0.0, 0.0};

    for (int p = 0; p < 2; p++) {
        int k = idxs[p];
        if (k >= 2 && k < half - 1) {
            double a = log((double)mag[k - 1] + 1e-12);
            double b = log((double)mag[k]     + 1e-12);
            double c = log((double)mag[k + 1] + 1e-12);
            double den = (a - 2.0 * b + c);
            double delta = (fabs(den) > 1e-12) ? 0.5 * (a - c) / den : 0.0;
            if (delta < -0.5) delta = -0.5;
            if (delta >  0.5) delta =  0.5;
            freqs[p] = ((double)k + delta) * fs / (double)n;
        }
    }

    f1 = freqs[0];
    f2 = freqs[1];
    if (f1 > f2 && f2 > 0.0) {
        double tmp = f1; f1 = f2; f2 = tmp;
    }
    *f_low  = f1;
    *f_high = f2;
}

void validator_start(ValidatorState *vs, ValidationMode mode,
                     Parametros *p, Estado *s0, double dt,
                     double rev_T_opt, int short_arm_mode)
{
    validator_init(vs);
    vs->mode   = mode;
    vs->status = VAL_RUNNING;
    vs->limit_locked_use_short_arm = short_arm_mode;

    /* Todas las pruebas de validacion fisica exigen b1 = b2 = 0 */
    p->b1 = 0.0;
    p->b2 = 0.0;

    switch (mode) {
        case VMODE_ENERGY:
            p->joint2_locked = 0;
            if (p->m2 < 0.05) p->m2 = 1.0;
            if (p->l2 < 0.05) p->l2 = 1.0;
            /* Preset caotico energetico */
            s0->y[0] = 120.0 * M_PI / 180.0;
            s0->y[1] = 0.0;
            s0->y[2] = -10.0 * M_PI / 180.0;
            s0->y[3] = 0.0;
            snprintf(vs->summary, sizeof(vs->summary),
                     "V1 Conservacion (b=0): objetivo max |dE/E0| < 1e-6%%.");
            break;

        case VMODE_LIMIT_FFT:
            p->joint2_locked = 0;
            if (p->m2 < 0.05) p->m2 = 1.0;
            if (p->l2 < 0.05) p->l2 = 1.0;
            /* Angulo < 5 deg: (3 deg, 0 deg) excita ambos modos normales con igual peso */
            s0->y[0] = 3.0 * M_PI / 180.0;
            s0->y[1] = 0.0;
            s0->y[2] = 0.0;
            s0->y[3] = 0.0;
            physics_modos_normales(p, &vs->f_minus_teor, &vs->f_plus_teor);
            snprintf(vs->summary, sizeof(vs->summary),
                     "V2a FFT (<5 deg): recolectando muestras (f-=%.4f Hz, f+=%.4f Hz)...",
                     vs->f_minus_teor, vs->f_plus_teor);
            break;

        case VMODE_LIMIT_M2_ZERO:
            p->joint2_locked = 0;
            p->m2 = 0.0; /* Limite exacto regularizado sin NaN */
            if (p->l2 < 0.1) p->l2 = 1.0;
            s0->y[0] = 4.0 * M_PI / 180.0;
            s0->y[1] = 0.0;
            s0->y[2] = 0.0;
            s0->y[3] = 0.0;
            vs->period_ideal     = 2.0 * M_PI * sqrt(p->l1 / p->g);
            vs->period_exact_agm = physics_periodo_exacto_agm(p->l1, p->g, s0->y[0]);
            snprintf(vs->summary, sizeof(vs->summary),
                     "V2b m2=0: midiendo periodo vs T_ideal=%.5f s...",
                     vs->period_ideal);
            break;

        case VMODE_LIMIT_LOCKED:
            if (short_arm_mode) {
                /* Brazo corto libre L2 << L1 con sub-stepping automatico */
                p->joint2_locked = 0;
                if (p->m2 < 0.05) p->m2 = 1.0;
                p->l2 = 0.01 * p->l1;
                s0->y[0] = 4.0 * M_PI / 180.0;
                s0->y[1] = 0.0;
                s0->y[2] = 4.0 * M_PI / 180.0;
                s0->y[3] = 0.0;
                vs->period_ideal     = 2.0 * M_PI * sqrt(p->l1 / p->g);
                vs->period_exact_agm = physics_periodo_exacto_agm(p->l1, p->g, s0->y[0]);
            } else {
                /* Articulacion 2 bloqueada rigidamente con L2 -> 0 */
                p->joint2_locked = 1;
                if (p->m2 < 0.05) p->m2 = 1.0;
                p->l2 = 0.0;
                s0->y[0] = 4.0 * M_PI / 180.0;
                s0->y[1] = 0.0;
                s0->y[2] = s0->y[0];
                s0->y[3] = 0.0;
                double L_eff = physics_longitud_efectiva_bloqueada(p);
                vs->period_ideal     = 2.0 * M_PI * sqrt(L_eff / p->g);
                vs->period_exact_agm = physics_periodo_exacto_agm(L_eff, p->g, s0->y[0]);
            }
            snprintf(vs->summary, sizeof(vs->summary),
                     "V2c Bloqueo/L2->0: midiendo periodo vs T=%.5f s...",
                     vs->period_ideal);
            break;

        case VMODE_REVERSIBILITY: {
            p->joint2_locked = 0;
            if (p->m2 < 0.05) p->m2 = 1.0;
            if (p->l2 < 0.05) p->l2 = 1.0;
            s0->y[0] = 90.0 * M_PI / 180.0;
            s0->y[1] = 0.0;
            s0->y[2] = 45.0 * M_PI / 180.0;
            s0->y[3] = 0.0;

            vs->rev_T       = (rev_T_opt > 0.2) ? rev_T_opt : 5.0;
            vs->rev_N_steps = (long)llround(vs->rev_T / dt);
            if (vs->rev_N_steps < 10) vs->rev_N_steps = 10;
            vs->rev_step_cur = 0;
            vs->rev_phase    = REV_PHASE_FORWARD;
            vs->rev_y0       = *s0;
            vs->rev_trail_stride = (int)(vs->rev_N_steps / (VAL_REV_TRAIL_MAX - 2)) + 1;

            double x2, y2;
            physics_posiciones_xy(s0, p, NULL, NULL, &x2, &y2);
            vs->rev_fwd_x[0] = x2;
            vs->rev_fwd_y[0] = y2;
            vs->rev_fwd_count = 1;

            snprintf(vs->summary, sizeof(vs->summary),
                     "V3 Reversibilidad: Fase IDA (0 -> %.1f s, %ld pasos)...",
                     vs->rev_T, vs->rev_N_steps);
            break;
        }

        default:
            vs->status = VAL_IDLE;
            break;
    }
}

static void update_period_detector(ValidatorState *vs, const Estado *s, double t,
                                   const char *label)
{
    double th1 = s->y[0];
    if (vs->has_prev_sample) {
        /* Cruce ascendente por cero: prev_th1 < 0 && th1 >= 0 */
        if (vs->prev_th1 < 0.0 && th1 >= 0.0) {
            double denom = th1 - vs->prev_th1;
            double frac  = (denom > 1e-15) ? (-vs->prev_th1 / denom) : 0.0;
            double t_cross = vs->prev_t + frac * (t - vs->prev_t);

            if (vs->cross_count > 0) {
                double T_meas = t_cross - vs->last_cross_t;
                vs->period_sum += T_meas;
                vs->period_sim  = vs->period_sum / (double)vs->cross_count;
                vs->period_err_ideal_pct =
                    fabs(vs->period_sim - vs->period_ideal) / vs->period_ideal * 100.0;
                vs->period_err_exact_pct =
                    fabs(vs->period_sim - vs->period_exact_agm) / vs->period_exact_agm * 100.0;

                if (vs->cross_count >= 2) {
                    if (vs->period_err_ideal_pct < 0.15) {
                        vs->status = VAL_PASS;
                    } else if (vs->period_err_exact_pct < 0.05) {
                        vs->status = VAL_WARN;
                    } else {
                        vs->status = VAL_FAIL;
                    }
                    snprintf(vs->summary, sizeof(vs->summary),
                             "%s: T_sim=%.5f s vs T_ideal=%.5f s (err=%.4f%%, err_AGM=%.4f%%)",
                             label, vs->period_sim, vs->period_ideal,
                             vs->period_err_ideal_pct, vs->period_err_exact_pct);
                }
            }
            vs->last_cross_t = t_cross;
            vs->cross_count++;
        }
    }
    vs->prev_th1 = th1;
    vs->prev_t   = t;
    vs->has_prev_sample = 1;
}

int validator_step_update(ValidatorState *vs, Estado *s, double t, double dt,
                          const Parametros *p, const Telemetry *tm)
{
    if (!vs || vs->mode == VMODE_NONE) return 1;

    if (!physics_estado_finito(s)) {
        vs->status = VAL_FAIL;
        snprintf(vs->summary, sizeof(vs->summary), "FAIL: Inestabilidad numerica (NaN/Inf).");
        return 0;
    }

    switch (vs->mode) {
        case VMODE_ENERGY: {
            if (!tm) return 1;
            if (tm->energy_err_pct_max < 1e-6) {
                vs->status = VAL_PASS;
            } else if (tm->energy_err_pct_max < 1e-3) {
                vs->status = VAL_WARN;
            } else {
                vs->status = VAL_FAIL;
            }
            snprintf(vs->summary, sizeof(vs->summary),
                     "V1: max |dE/E0| = %.3e%% (umbral 1e-6%%) | t=%.2f s",
                     tm->energy_err_pct_max, t);
            return 1;
        }

        case VMODE_LIMIT_FFT: {
            double sample_dt = 1.0 / vs->fft_fs;
            vs->fft_sample_accum += dt;
            if (vs->fft_sample_accum >= sample_dt - 1e-12) {
                vs->fft_sample_accum -= sample_dt;

                if (vs->fft_count < VAL_FFT_N) {
                    vs->fft_buf_th1[vs->fft_count] = s->y[0];
                    vs->fft_buf_th2[vs->fft_count] = s->y[2];
                    vs->fft_count++;
                } else {
                    memmove(vs->fft_buf_th1, vs->fft_buf_th1 + 1,
                            (VAL_FFT_N - 1) * sizeof(double));
                    memmove(vs->fft_buf_th2, vs->fft_buf_th2 + 1,
                            (VAL_FFT_N - 1) * sizeof(double));
                    vs->fft_buf_th1[VAL_FFT_N - 1] = s->y[0];
                    vs->fft_buf_th2[VAL_FFT_N - 1] = s->y[2];
                }

                /* Calcular FFT cada 32 muestras nuevas a partir de 512 */
                int n_fft = 0;
                if (vs->fft_count >= VAL_FFT_N) n_fft = VAL_FFT_N;
                else if (vs->fft_count >= 1024) n_fft = 1024;
                else if (vs->fft_count >= 512)  n_fft = 512;

                if (n_fft > 0 && (vs->fft_count % 32 == 0 || vs->fft_count == n_fft)) {
                    /* Combinar espectro normalizado de th1 y th2 para visibilidad de ambos modos */
                    float mag1[VAL_FFT_N / 2], mag2[VAL_FFT_N / 2];
                    validator_compute_fft_hann(vs->fft_buf_th1 + (vs->fft_count - n_fft),
                                               n_fft, vs->fft_fs, vs->fft_freqs, mag1);
                    validator_compute_fft_hann(vs->fft_buf_th2 + (vs->fft_count - n_fft),
                                               n_fft, vs->fft_fs, vs->fft_freqs, mag2);
                    int half = n_fft / 2;
                    float mmax = 1e-12f;
                    for (int k = 0; k < half; k++) {
                        vs->fft_mag[k] = 0.5f * (mag1[k] + mag2[k]);
                        if (k > 0 && vs->fft_mag[k] > mmax) mmax = vs->fft_mag[k];
                    }
                    for (int k = 0; k < half; k++) vs->fft_mag[k] /= mmax;

                    find_two_fft_peaks(vs->fft_mag, half, vs->fft_fs, n_fft,
                                       &vs->f_peak1_sim, &vs->f_peak2_sim);
                    vs->fft_ready = n_fft;

                    vs->fft_err1_pct = (vs->f_minus_teor > 0.0)
                        ? fabs(vs->f_peak1_sim - vs->f_minus_teor) / vs->f_minus_teor * 100.0
                        : 100.0;
                    vs->fft_err2_pct = (vs->f_plus_teor > 0.0)
                        ? fabs(vs->f_peak2_sim - vs->f_plus_teor) / vs->f_plus_teor * 100.0
                        : 100.0;

                    if (n_fft >= 1024) {
                        if (vs->fft_err1_pct < 1.5 && vs->fft_err2_pct < 1.5) {
                            vs->status = VAL_PASS;
                        } else if (vs->fft_err1_pct < 4.0 && vs->fft_err2_pct < 4.0) {
                            vs->status = VAL_WARN;
                        } else {
                            vs->status = VAL_FAIL;
                        }
                    }

                    snprintf(vs->summary, sizeof(vs->summary),
                             "V2a FFT (N=%d): f-=%.4f (err %.2f%%) | f+=%.4f (err %.2f%%)",
                             n_fft, vs->f_peak1_sim, vs->fft_err1_pct,
                             vs->f_peak2_sim, vs->fft_err2_pct);
                } else if (!vs->fft_ready) {
                    int pct = (vs->fft_count * 100) / 512;
                    if (pct > 99) pct = 99;
                    snprintf(vs->summary, sizeof(vs->summary),
                             "V2a FFT: recolectando ventana inicial (%d%%)...", pct);
                }
            }
            return 1;
        }

        case VMODE_LIMIT_M2_ZERO:
            update_period_detector(vs, s, t, "V2b (m2=0)");
            return 1;

        case VMODE_LIMIT_LOCKED:
            update_period_detector(vs, s, t,
                                   vs->limit_locked_use_short_arm ? "V2c (L2 corto)" : "V2c (Bloqueo)");
            return 1;

        case VMODE_REVERSIBILITY: {
            if (vs->rev_phase == REV_PHASE_DONE) return 0;

            vs->rev_step_cur++;

            if (vs->rev_phase == REV_PHASE_FORWARD) {
                if ((vs->rev_step_cur % vs->rev_trail_stride == 0 ||
                     vs->rev_step_cur == vs->rev_N_steps) &&
                    vs->rev_fwd_count < VAL_REV_TRAIL_MAX) {
                    double x2, y2;
                    physics_posiciones_xy(s, p, NULL, NULL, &x2, &y2);
                    vs->rev_fwd_x[vs->rev_fwd_count] = x2;
                    vs->rev_fwd_y[vs->rev_fwd_count] = y2;
                    vs->rev_fwd_count++;
                }

                if (vs->rev_step_cur >= vs->rev_N_steps) {
                    /* Inversion exacta de velocidades angulares */
                    s->y[1] = -s->y[1];
                    s->y[3] = -s->y[3];
                    vs->rev_phase    = REV_PHASE_BACKWARD;
                    vs->rev_step_cur = 0;

                    double x2, y2;
                    physics_posiciones_xy(s, p, NULL, NULL, &x2, &y2);
                    vs->rev_bwd_x[0] = x2;
                    vs->rev_bwd_y[0] = y2;
                    vs->rev_bwd_count = 1;

                    snprintf(vs->summary, sizeof(vs->summary),
                             "V3 Reversibilidad: Velocidades invertidas -> Fase VUELTA (%.1f s)...",
                             vs->rev_T);
                }
                return 1;
            }

            if (vs->rev_phase == REV_PHASE_BACKWARD) {
                if ((vs->rev_step_cur % vs->rev_trail_stride == 0 ||
                     vs->rev_step_cur == vs->rev_N_steps) &&
                    vs->rev_bwd_count < VAL_REV_TRAIL_MAX) {
                    double x2, y2;
                    physics_posiciones_xy(s, p, NULL, NULL, &x2, &y2);
                    vs->rev_bwd_x[vs->rev_bwd_count] = x2;
                    vs->rev_bwd_y[vs->rev_bwd_count] = y2;
                    vs->rev_bwd_count++;
                }

                if (vs->rev_step_cur >= vs->rev_N_steps) {
                    /* Estado final debe coincidir con y0 con velocidades invertidas */
                    double dth1 = s->y[0] - vs->rev_y0.y[0];
                    double dth2 = s->y[2] - vs->rev_y0.y[2];
                    double dom1 = s->y[1] + vs->rev_y0.y[1];
                    double dom2 = s->y[3] + vs->rev_y0.y[3];

                    vs->rev_err_theta = sqrt(dth1 * dth1 + dth2 * dth2);
                    vs->rev_err_omega = sqrt(dom1 * dom1 + dom2 * dom2);
                    vs->rev_err_total = sqrt(dth1 * dth1 + dth2 * dth2 +
                                             dom1 * dom1 + dom2 * dom2);
                    vs->rev_phase = REV_PHASE_DONE;

                    if (vs->rev_err_theta < 1e-4 && vs->rev_err_omega < 1e-3) {
                        vs->status = VAL_PASS;
                    } else if (tm && tm->t_lyap_horizon > 0.0 && vs->rev_T > tm->t_lyap_horizon) {
                        vs->status = VAL_WARN;
                    } else {
                        vs->status = VAL_FAIL;
                    }

                    snprintf(vs->summary, sizeof(vs->summary),
                             "V3 Fin (%.1fs): |dTheta|=%.3e rad | |dOmega|=%.3e rad/s",
                             vs->rev_T, vs->rev_err_theta, vs->rev_err_omega);
                    return 0; /* Pausar automaticamente para inspeccion */
                }
                return 1;
            }
            return 1;
        }

        default:
            return 1;
    }
}
