#ifndef PENDULO_INTEGRATORS_H
#define PENDULO_INTEGRATORS_H

#include "physics.h"

/* ============================================================================
 * integrators.h — Integradores numericos seleccionables en tiempo real
 *
 * - INTEG_EULER   : Euler explicito (orden 1) — demuestra deriva de energia.
 * - INTEG_RK4     : Runge-Kutta clasico (orden 4).
 * - INTEG_GL_IRK4 : Gauss-Legendre implicito 2 etapas (orden 4),
 *                   estrictamente simplectico en coordenadas canonicas (q,p)
 *                   y geometricamente reversible en el tiempo.
 * ============================================================================ */

typedef enum {
    INTEG_EULER   = 0,
    INTEG_RK4     = 1,
    INTEG_GL_IRK4 = 2
} IntegratorType;

typedef struct {
    int    converged;       /* 1 si convergio correctamente, 0 si fallo */
    int    substeps_used;   /* Total de sub-pasos usados (rigidez o adaptacion) */
    double dissipated_step; /* Energia disipada (J) acumulada en este paso */
} StepDiagnostics;

const char *integrator_name(IntegratorType type);

/* Avanza el estado `s` un paso `dt`.
 * Retorna 0 si exito, -1 si entrada invalida o NaN/Inf. */
int integrator_step(Estado *s, double dt, const Parametros *p,
                    IntegratorType type, StepDiagnostics *diag);

#endif /* PENDULO_INTEGRATORS_H */
