#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "physics.h"
#include "integrators.h"
#include "telemetry.h"
#include "validators.h"

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond, fmt, ...) do {                                    \
    if (cond) {                                                       \
        g_pass++;                                                     \
        printf("  [PASS] " fmt "\n", ##__VA_ARGS__);                  \
    } else {                                                          \
        g_fail++;                                                     \
        printf("  [FAIL] " fmt "\n", ##__VA_ARGS__);                  \
    }                                                                 \
} while (0)

static Parametros default_params(void)
{
    Parametros p = {1.0, 1.0, 1.0, 1.0, 9.81, 0.0, 0.0, 0};
    return p;
}

static void test_v1_energy_conservation(void)
{
    printf("\n=== TEST 1: Conservacion de Energia (V1, umbral < 1e-6%%) ===\n");
    Parametros p = default_params();
    Estado s0 = {{120.0 * M_PI / 180.0, 0.0, -10.0 * M_PI / 180.0, 0.0}};

    /* 1a. GL-IRK4 simplectico canonico, dt = 0.002 s durante 20 s */
    {
        Estado s = s0;
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        const double dt = 0.002;
        for (int i = 0; i < 10000; i++) {
            StepDiagnostics d;
            int rc = integrator_step(&s, dt, &p, INTEG_GL_IRK4, &d);
            if (rc != 0) break;
            telemetry_update(&tm, &s, dt, &p, INTEG_GL_IRK4, &d);
        }
        CHECK(tm.energy_err_pct_max < 1e-6,
              "GL-IRK4 (dt=0.002, 20s): max |dE/E0| = %.3e%% (< 1e-6%%)",
              tm.energy_err_pct_max);
    }

    /* 1b. RK4 clasico, dt = 0.001 s durante 20 s */
    {
        Estado s = s0;
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        const double dt = 0.001;
        for (int i = 0; i < 20000; i++) {
            StepDiagnostics d;
            int rc = integrator_step(&s, dt, &p, INTEG_RK4, &d);
            if (rc != 0) break;
            telemetry_update(&tm, &s, dt, &p, INTEG_RK4, &d);
        }
        CHECK(tm.energy_err_pct_max < 1e-6,
              "RK4 (dt=0.001, 20s): max |dE/E0| = %.3e%% (< 1e-6%%)",
              tm.energy_err_pct_max);
    }

    /* 1c. Euler explicito debe FALLAR el filtro energetico (control negativo) */
    {
        Estado s = s0;
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        const double dt = 0.002;
        for (int i = 0; i < 5000; i++) {
            StepDiagnostics d;
            int rc = integrator_step(&s, dt, &p, INTEG_EULER, &d);
            if (rc != 0) break;
            telemetry_update(&tm, &s, dt, &p, INTEG_EULER, &d);
        }
        CHECK(tm.energy_err_pct_max > 1.0 && tm.t_valid_energy > 0.0,
              "Euler (dt=0.002, 10s) detectado como invalido: max |dE/E0| = %.2f%%, t_E=%.4f s",
              tm.energy_err_pct_max, tm.t_valid_energy);
    }
}

static void test_v2a_small_angles_fft(void)
{
    printf("\n=== TEST 2a: Angulos Pequenos (<5 deg) + FFT vs Modos Normales ===\n");
    Parametros p = default_params();
    Estado s;
    ValidatorState vs;
    Telemetry tm;
    const double dt = 0.002;

    validator_start(&vs, VMODE_LIMIT_FFT, &p, &s, dt, 5.0, 0);
    telemetry_init(&tm, &s, &p);

    /* Correr 45 s para llenar N=2048 muestras a 50 Hz */
    for (int i = 0; i < 22500; i++) {
        StepDiagnostics d;
        integrator_step(&s, dt, &p, INTEG_GL_IRK4, &d);
        telemetry_update(&tm, &s, dt, &p, INTEG_GL_IRK4, &d);
        validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
    }

    CHECK(vs.status == VAL_PASS && vs.fft_err1_pct < 1.0 && vs.fft_err2_pct < 1.0,
          "FFT vs Modos normales: f-=%.4f vs %.4f Hz (err %.3f%%) | f+=%.4f vs %.4f Hz (err %.3f%%)",
          vs.f_peak1_sim, vs.f_minus_teor, vs.fft_err1_pct,
          vs.f_peak2_sim, vs.f_plus_teor, vs.fft_err2_pct);
}

static void test_v2b_m2_zero(void)
{
    printf("\n=== TEST 2b: Masa Inferior Nula (m2 -> 0) ===\n");
    Parametros p = default_params();
    Estado s;
    ValidatorState vs;
    Telemetry tm;
    const double dt = 0.002;

    validator_start(&vs, VMODE_LIMIT_M2_ZERO, &p, &s, dt, 5.0, 0);
    telemetry_init(&tm, &s, &p);

    for (int i = 0; i < 6000; i++) { /* 12 s (~6 periodos) */
        StepDiagnostics d;
        int rc = integrator_step(&s, dt, &p, INTEG_GL_IRK4, &d);
        if (rc != 0) break;
        telemetry_update(&tm, &s, dt, &p, INTEG_GL_IRK4, &d);
        validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
    }

    CHECK(physics_estado_finito(&s) && vs.status == VAL_PASS &&
          vs.period_err_ideal_pct < 0.05 && vs.period_err_exact_pct < 0.01,
          "m2=0 exacto: T_sim=%.6f s | T_ideal=%.6f s (err %.4f%%) | T_AGM=%.6f s (err %.5f%%)",
          vs.period_sim, vs.period_ideal, vs.period_err_ideal_pct,
          vs.period_exact_agm, vs.period_err_exact_pct);
}

static void test_v2c_locked_and_short_arm(void)
{
    printf("\n=== TEST 2c: Bloqueo 2a Articulacion / L2 -> 0 ===\n");
    const double dt = 0.002;

    /* Modo 1: Articulacion bloqueada con L2 = 0 */
    {
        Parametros p = default_params();
        Estado s;
        ValidatorState vs;
        Telemetry tm;
        validator_start(&vs, VMODE_LIMIT_LOCKED, &p, &s, dt, 5.0, 0);
        telemetry_init(&tm, &s, &p);

        for (int i = 0; i < 6000; i++) {
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_GL_IRK4, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_GL_IRK4, &d);
            validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
        }
        CHECK(vs.status == VAL_PASS && vs.period_err_ideal_pct < 0.05,
              "Bloqueo rigido (L2=0): T_sim=%.6f s vs T_ideal=%.6f s (err %.4f%%)",
              vs.period_sim, vs.period_ideal, vs.period_err_ideal_pct);
    }

    /* Modo 2: Brazo corto libre L2 = 0.01*L1 (con sub-stepping automatico de rigidez) */
    {
        Parametros p = default_params();
        Estado s;
        ValidatorState vs;
        Telemetry tm;
        validator_start(&vs, VMODE_LIMIT_LOCKED, &p, &s, dt, 5.0, 1);
        telemetry_init(&tm, &s, &p);

        int all_ok = 1;
        for (int i = 0; i < 6000; i++) {
            StepDiagnostics d;
            if (integrator_step(&s, dt, &p, INTEG_RK4, &d) != 0) {
                all_ok = 0;
                break;
            }
            telemetry_update(&tm, &s, dt, &p, INTEG_RK4, &d);
            validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
        }
        CHECK(all_ok && physics_estado_finito(&s) && vs.period_err_ideal_pct < 1.0,
              "Brazo corto libre (L2=0.01 m, substeps=%d): T_sim=%.6f s vs T_ideal=%.6f s (err %.3f%%)",
              tm.last_substeps, vs.period_sim, vs.period_ideal, vs.period_err_ideal_pct);
    }
}

static void test_v3_time_reversibility(void)
{
    printf("\n=== TEST 3: Simetria y Reversibilidad Temporal (5s ida + 5s vuelta) ===\n");
    const double dt = 0.002;

    /* 3a. GL-IRK4: reversible geometricamente a precision de maquina/iteracion */
    {
        Parametros p = default_params();
        Estado s;
        ValidatorState vs;
        Telemetry tm;
        validator_start(&vs, VMODE_REVERSIBILITY, &p, &s, dt, 5.0, 0);
        telemetry_init(&tm, &s, &p);

        int running = 1;
        while (running) {
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_GL_IRK4, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_GL_IRK4, &d);
            running = validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
        }
        CHECK(vs.status == VAL_PASS && vs.rev_err_theta < 1e-8 && vs.rev_err_omega < 1e-7,
              "GL-IRK4 (5s ida/vuelta): |dTheta|=%.3e rad | |dOmega|=%.3e rad/s",
              vs.rev_err_theta, vs.rev_err_omega);
    }

    /* 3b. RK4: reversible dentro de tolerancia de truncamiento */
    {
        Parametros p = default_params();
        Estado s;
        ValidatorState vs;
        Telemetry tm;
        validator_start(&vs, VMODE_REVERSIBILITY, &p, &s, dt, 5.0, 0);
        telemetry_init(&tm, &s, &p);

        int running = 1;
        while (running) {
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_RK4, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_RK4, &d);
            running = validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
        }
        CHECK(vs.status == VAL_PASS && vs.rev_err_theta < 1e-4,
              "RK4 (5s ida/vuelta): |dTheta|=%.3e rad | |dOmega|=%.3e rad/s",
              vs.rev_err_theta, vs.rev_err_omega);
    }

    /* 3c. Euler: debe FALLAR reversibilidad */
    {
        Parametros p = default_params();
        Estado s;
        ValidatorState vs;
        Telemetry tm;
        validator_start(&vs, VMODE_REVERSIBILITY, &p, &s, dt, 5.0, 0);
        telemetry_init(&tm, &s, &p);

        int running = 1;
        while (running) {
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_EULER, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_EULER, &d);
            running = validator_step_update(&vs, &s, tm.t, dt, &p, &tm);
        }
        CHECK(vs.status == VAL_FAIL && vs.rev_err_theta > 0.05,
              "Euler (5s ida/vuelta) falla como esperado: |dTheta|=%.3e rad",
              vs.rev_err_theta);
    }
}

static void test_telemetry_lyapunov_and_convergence(void)
{
    printf("\n=== TEST 4: Telemetria (Lyapunov, Horizonte y Convergencia Disipativa) ===\n");
    const double dt = 0.005;

    /* 4a. Regimen caotico: lambda_max > 0 y t_lyap_horizon finito */
    {
        Parametros p = default_params();
        Estado s = {{135.0 * M_PI / 180.0, 0.0, 120.0 * M_PI / 180.0, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);

        for (int i = 0; i < 4000; i++) { /* 20 s */
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_RK4, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_RK4, &d);
        }
        CHECK(tm.lambda_max > 0.1 && tm.t_lyap_horizon > 0.0,
              "Caos detectado: lambda_max=%.3f s^-1 | t_Lyap=%.2f s | t_div_medido=%.2f s",
              tm.lambda_max, tm.t_lyap_horizon, tm.t_valid_traj);
    }

    /* 4b. Regimen disipativo: balance E + Q_dis == E0 y convergencia confirmada */
    {
        Parametros p = default_params();
        p.b1 = 0.8;
        p.b2 = 0.8;
        Estado s = {{60.0 * M_PI / 180.0, 0.0, -30.0 * M_PI / 180.0, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);

        for (int i = 0; i < 8000; i++) { /* 40 s */
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_RK4, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_RK4, &d);
        }
        CHECK(tm.t_converged > 1.0 && tm.health == HEALTH_CONVERGED &&
              tm.energy_err_pct_max < 1e-4,
              "Disipativo (b=0.8): t_conv=%.2f s | balance |E+Q-E0|=%.3e%% | estado=%s",
              tm.t_converged, tm.energy_err_pct_max, telemetry_health_label(tm.health));
    }
}

static void test_ood_and_edge_cases(void)
{
    printf("\n=== TEST 5: Casos Frontera / Chaos OOD (Ultron F2-B) ===\n");

    /* 5a. E0 = 0 exacto (reposo) no produce NaN ni division por cero */
    {
        Parametros p = default_params();
        Estado s = {{0.0, 0.0, 0.0, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        StepDiagnostics d;
        int rc = integrator_step(&s, 0.005, &p, INTEG_GL_IRK4, &d);
        telemetry_update(&tm, &s, 0.005, &p, INTEG_GL_IRK4, &d);
        CHECK(rc == 0 && isfinite(tm.energy_err_pct) && tm.energy_err_pct == 0.0,
              "Reposo exacto (E0=0): sin NaN, err=%.3e%%", tm.energy_err_pct);
    }

    /* 5b. Angulos 90/90 deg (donde V_original == 0): V_shift > 0 y sin division por cero */
    {
        Parametros p = default_params();
        Estado s = {{0.5 * M_PI, 0.0, 0.5 * M_PI, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        for (int i = 0; i < 1000; i++) {
            StepDiagnostics d;
            integrator_step(&s, 0.002, &p, INTEG_GL_IRK4, &d);
            telemetry_update(&tm, &s, 0.002, &p, INTEG_GL_IRK4, &d);
        }
        CHECK(tm.E0 > 20.0 && tm.energy_err_pct_max < 1e-6,
              "90/90 deg (V_orig=0): E_shift0=%.2f J, max err=%.3e%%",
              tm.E0, tm.energy_err_pct_max);
    }

    /* 5c. Parametros invalidos y NaN rechazados con seguridad */
    {
        Parametros bad_p = default_params();
        bad_p.m1 = -1.0;
        Estado s = {{0.1, 0.0, 0.1, 0.0}};
        int rc1 = integrator_step(&s, 0.005, &bad_p, INTEG_RK4, NULL);

        Parametros good_p = default_params();
        Estado bad_s = {{NAN, 0.0, 0.0, 0.0}};
        int rc2 = integrator_step(&bad_s, 0.005, &good_p, INTEG_GL_IRK4, NULL);
        CHECK(rc1 == -1 && rc2 == -1,
              "Entradas hostiles (m1<0, estado NaN) rechazadas con codigo -1");
    }
}

static void test_trajectory_history_buffers(void)
{
    printf("\n=== TEST 6: Buffers de 4 Trayectorias (Azul, Rojo, Gemelo 1 y Gemelo 2) ===\n");

    /* 6a. Sincronia en t=0 y consistencia con traj_err_deg tras evolucion con Euler */
    {
        Parametros p = default_params();
        Estado s = {{120.0 * M_PI / 180.0, 0.0, -10.0 * M_PI / 180.0, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);

        int init_ok = (tm.hist_count == 1) &&
                      (fabsf(tm.hist_th1_deg[0] - 120.0f) < 1e-3f) &&
                      (fabsf(tm.hist_th2_deg[0] - (-10.0f)) < 1e-3f) &&
                      (fabsf(tm.hist_ref_th1_deg[0] - 120.0f) < 1e-3f) &&
                      (fabsf(tm.hist_ref_th2_deg[0] - (-10.0f)) < 1e-3f);
        CHECK(init_ok, "t=0 sincronizado en los 4 buffers: (%.1f, %.1f) vs gemelo (%.1f, %.1f) deg",
              tm.hist_th1_deg[0], tm.hist_th2_deg[0],
              tm.hist_ref_th1_deg[0], tm.hist_ref_th2_deg[0]);

        const double dt = 0.002;
        for (int i = 0; i < 1000; i++) { /* 2.0 s exactos (multiplo de sample_period=0.02) */
            StepDiagnostics d;
            integrator_step(&s, dt, &p, INTEG_EULER, &d);
            telemetry_update(&tm, &s, dt, &p, INTEG_EULER, &d);
        }

        int last = (tm.hist_head - 1 + TELEM_HIST_CAP) % TELEM_HIST_CAP;
        float d1 = fabsf(tm.hist_th1_deg[last] - tm.hist_ref_th1_deg[last]);
        float d2 = fabsf(tm.hist_th2_deg[last] - tm.hist_ref_th2_deg[last]);
        float dmax = (d1 > d2) ? d1 : d2;
        int finite_ok = isfinite(tm.hist_th1_deg[last]) && isfinite(tm.hist_th2_deg[last]) &&
                        isfinite(tm.hist_ref_th1_deg[last]) && isfinite(tm.hist_ref_th2_deg[last]);
        CHECK(finite_ok && tm.hist_count == 101 &&
              fabs((double)dmax - tm.traj_err_deg) < 1e-3 && dmax > 0.1f,
              "Divergencia Euler 2s consistente: max|hist-ref|=%.3f deg vs traj_err_deg=%.3f deg",
              dmax, tm.traj_err_deg);
    }

    /* 6b. Invariante joint2_locked: masa 2 igual a masa 1 en principal y gemelo */
    {
        Parametros p = default_params();
        p.joint2_locked = 1;
        Estado s = {{45.0 * M_PI / 180.0, 0.0, 45.0 * M_PI / 180.0, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        for (int i = 0; i < 200; i++) {
            StepDiagnostics d;
            integrator_step(&s, 0.002, &p, INTEG_GL_IRK4, &d);
            telemetry_update(&tm, &s, 0.002, &p, INTEG_GL_IRK4, &d);
        }
        int last = (tm.hist_head - 1 + TELEM_HIST_CAP) % TELEM_HIST_CAP;
        CHECK(fabsf(tm.hist_th1_deg[last] - tm.hist_th2_deg[last]) < 1e-5f &&
              fabsf(tm.hist_ref_th1_deg[last] - tm.hist_ref_th2_deg[last]) < 1e-5f,
              "joint2_locked mantiene th2==th1 en principal (%.2f) y gemelo (%.2f) deg",
              tm.hist_th2_deg[last], tm.hist_ref_th2_deg[last]);
    }

    /* 6c. Reposo exacto (E0=0): los 4 buffers permanecen en 0 sin NaN */
    {
        Parametros p = default_params();
        Estado s = {{0.0, 0.0, 0.0, 0.0}};
        Telemetry tm;
        telemetry_init(&tm, &s, &p);
        for (int i = 0; i < 100; i++) {
            StepDiagnostics d;
            integrator_step(&s, 0.002, &p, INTEG_GL_IRK4, &d);
            telemetry_update(&tm, &s, 0.002, &p, INTEG_GL_IRK4, &d);
        }
        int last = (tm.hist_head - 1 + TELEM_HIST_CAP) % TELEM_HIST_CAP;
        CHECK(tm.hist_th1_deg[last] == 0.0f && tm.hist_th2_deg[last] == 0.0f &&
              tm.hist_ref_th1_deg[last] == 0.0f && tm.hist_ref_th2_deg[last] == 0.0f,
              "Reposo exacto (E0=0): los 4 buffers de trayectoria permanecen en 0.0 deg");
    }
}

int main(void)
{
    printf("=============================================================\n");
    printf(" PENDULO DOBLE LAB — BATERIA DE VERIFICACION CIENTIFICA F2-A\n");
    printf("=============================================================\n");

    test_v1_energy_conservation();
    test_v2a_small_angles_fft();
    test_v2b_m2_zero();
    test_v2c_locked_and_short_arm();
    test_v3_time_reversibility();
    test_telemetry_lyapunov_and_convergence();
    test_ood_and_edge_cases();
    test_trajectory_history_buffers();

    printf("\n=============================================================\n");
    printf(" RESUMEN F2-A: %d PASS | %d FAIL\n", g_pass, g_fail);
    printf("=============================================================\n");
    return (g_fail == 0) ? 0 : 1;
}
