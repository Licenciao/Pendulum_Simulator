#ifndef PENDULO_UI_SDL_H
#define PENDULO_UI_SDL_H

#include <SDL2/SDL.h>
#include "physics.h"
#include "integrators.h"
#include "telemetry.h"
#include "validators.h"

/* ============================================================================
 * ui_sdl.h — Interfaz grafica en tiempo real (SDL2 + Nuklear)
 * ============================================================================ */

#define TRAIL_CAP 1200

typedef struct {
    /* Estado de simulacion */
    Parametros     params;
    Estado         estado;
    Estado         estado_inicial;
    IntegratorType integ;
    double         dt;
    int            paused;
    int            step_once;
    int            speed_mult;       /* 1, 2, 5, 10 */
    int            show_ref_ghost;   /* Mostrar pendulo gemelo de referencia (dt/2) */
    int            error_safe_banner;

    /* Entradas editables de condiciones iniciales (grados / deg/s) */
    float          ui_th1_deg;
    float          ui_th2_deg;
    float          ui_om1_deg;
    float          ui_om2_deg;
    float          ui_rev_T;

    /* Telemetria y validaciones */
    Telemetry      telem;
    ValidatorState validator;
    int            active_val_tab;   /* 0 = V1 Energia, 1 = V2 Casos Limite, 2 = V3 Reversibilidad */
    int            telem_plot_mode;  /* 0 = Basura log10, 1 = Trayectorias vs t (sum dt) */
    int            traj_show[4];     /* [0]=Azul m1, [1]=Rojo m2, [2]=Gemelo 1, [3]=Gemelo 2 */
    int            traj_wrap_angles; /* 1 = Envuelto [-180, 180] deg, 0 = Continuo */

    /* Estela fisica (en metros) para redibujo limpio ante cambios de tamano */
    double         trail_x[TRAIL_CAP];
    double         trail_y[TRAIL_CAP];
    int            trail_count;
    int            trail_head;
} AppState;

struct nk_context;

void app_state_init(AppState *app);
void app_state_reset(AppState *app);
void app_state_push_trail(AppState *app);

/* Configura estilo visual oscuro cientifico de Nuklear */
void ui_apply_theme(struct nk_context *ctx);

/* Dibuja el viewport del pendulo (brazo principal, gemelo de referencia, estelas) */
void ui_render_pendulum_canvas(SDL_Renderer *renderer, const AppState *app,
                               SDL_Rect canvas_rect);

/* Construye todos los paneles Nuklear (controles, telemetria, validaciones 1/2/3) */
void ui_build_nuklear(struct nk_context *ctx, AppState *app, int win_w, int win_h);

#endif /* PENDULO_UI_SDL_H */
