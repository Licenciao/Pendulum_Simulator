#ifndef PENDULO_PHYSICS_H
#define PENDULO_PHYSICS_H

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ============================================================================
 * physics.h — Nucleo fisico regularizado del pendulo doble
 *
 * Estado externo:
 *   y[0] = theta1 (rad, desde la vertical hacia abajo)
 *   y[1] = omega1 (rad/s)
 *   y[2] = theta2 (rad, desde la vertical hacia abajo)
 *   y[3] = omega2 (rad/s)
 *
 * Caracteristicas:
 * - Ecuaciones algebraicamente regularizadas (sin factor m2*l2 en denominador)
 *   para soportar el caso limite m2 -> 0 (incluso m2 == 0 exacto).
 * - Modo de articulacion 2 bloqueada rigidamente (theta2 == theta1, omega2 == omega1)
 *   para el caso limite L2 -> 0 / pendulo fisico compuesto.
 * - Transformacion canonica (theta, omega) <-> (theta, p) para integracion
 *   simplectica de Hamilton (Gauss-Legendre IRK4).
 * - Energia potencial desplazada V_shift >= 0 (evita division por cero cuando E0 == 0).
 * ============================================================================ */

typedef struct {
    double l1;            /* Longitud brazo 1 (m, > 0) */
    double l2;            /* Longitud brazo 2 (m, > 0; puede ser 0 si joint2_locked) */
    double m1;            /* Masa 1 (kg, > 0) */
    double m2;            /* Masa 2 (kg, >= 0) */
    double g;             /* Gravedad (m/s^2, > 0) */
    double b1;            /* Friccion viscosa brazo 1 (N*m*s/rad, >= 0) */
    double b2;            /* Friccion viscosa brazo 2 (N*m*s/rad, >= 0) */
    int    joint2_locked; /* 0 = libre, 1 = articulacion 2 bloqueada rigidamente */
} Parametros;

typedef struct {
    double y[4]; /* [theta1, omega1, theta2, omega2] */
} Estado;

/* Valida y sanea parametros; retorna 1 si son fisicamente validos, 0 si no. */
int    physics_params_valid(const Parametros *p);

/* Verifica que todas las componentes del estado sean finitas (no NaN/Inf). */
int    physics_estado_finito(const Estado *s);

/* Envuelve un angulo al intervalo (-pi, pi]. */
double physics_wrap_angle(double theta);

/* Derivadas en coordenadas de velocidad (theta1, omega1, theta2, omega2). */
void   physics_derivadas(const Estado *s, double dy[4], const Parametros *p);

/* Conversion a/desde coordenadas canonicas de Hamilton:
 * qp = [theta1, theta2, p1, p2].
 * Requiere !p->joint2_locked && p->m2 > 1e-12 && p->l2 > 1e-12. */
void   physics_to_canonical(const Estado *s, double qp[4], const Parametros *p);
void   physics_from_canonical(const double qp[4], Estado *s, const Parametros *p);
void   physics_derivadas_hamilton(const double qp[4], double dqp[4], const Parametros *p);

/* Energias (J) y potencia disipada (W). */
double physics_energia_cinetica(const Estado *s, const Parametros *p);
double physics_energia_potencial_shift(const Estado *s, const Parametros *p);
double physics_energia_total_shift(const Estado *s, const Parametros *p);
double physics_potencia_disipada(const Estado *s, const Parametros *p);
double physics_escala_energia(const Parametros *p);

/* Cinematica directa (x1, y1, x2, y2) en metros (y negativo hacia abajo). */
void   physics_posiciones_xy(const Estado *s, const Parametros *p,
                             double *x1, double *y1, double *x2, double *y2);

/* Soluciones analiticas exactas para validacion de casos limite: */
/* Frecuencias normales exactas (Hz) para angulos pequenos (b1=b2=0). */
void   physics_modos_normales(const Parametros *p, double *f_minus, double *f_plus);

/* Longitud efectiva L_eff del pendulo fisico compuesto con articulacion 2 bloqueada. */
double physics_longitud_efectiva_bloqueada(const Parametros *p);

/* Periodo exacto para cualquier amplitud inicial theta0_rad via AGM (elliptic K). */
double physics_periodo_exacto_agm(double L_eff, double g, double theta0_rad);

#endif /* PENDULO_PHYSICS_H */
