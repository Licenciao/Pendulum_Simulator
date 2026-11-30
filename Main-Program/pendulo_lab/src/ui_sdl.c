#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT

#include "nuklear.h"
#include "ui_sdl.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* ============================================================================
 * Gestion de AppState
 * ============================================================================ */

void app_state_push_trail(AppState *app)
{
    double x2, y2;
    physics_posiciones_xy(&app->estado, &app->params, NULL, NULL, &x2, &y2);
    app->trail_x[app->trail_head] = x2;
    app->trail_y[app->trail_head] = y2;
    app->trail_head = (app->trail_head + 1) % TRAIL_CAP;
    if (app->trail_count < TRAIL_CAP) app->trail_count++;
}

void app_state_reset(AppState *app)
{
    app->estado_inicial.y[0] = (double)app->ui_th1_deg * (M_PI / 180.0);
    app->estado_inicial.y[1] = (double)app->ui_om1_deg * (M_PI / 180.0);
    app->estado_inicial.y[2] = app->params.joint2_locked
        ? app->estado_inicial.y[0]
        : (double)app->ui_th2_deg * (M_PI / 180.0);
    app->estado_inicial.y[3] = app->params.joint2_locked
        ? app->estado_inicial.y[1]
        : (double)app->ui_om2_deg * (M_PI / 180.0);

    app->estado = app->estado_inicial;
    app->error_safe_banner = 0;
    app->trail_count = 0;
    app->trail_head  = 0;

    telemetry_init(&app->telem, &app->estado, &app->params);
    app_state_push_trail(app);
}

void app_state_init(AppState *app)
{
    memset(app, 0, sizeof(*app));
    app->params.l1 = 1.0;
    app->params.l2 = 1.0;
    app->params.m1 = 1.0;
    app->params.m2 = 1.0;
    app->params.g  = 9.81;
    app->params.b1 = 0.0;
    app->params.b2 = 0.0;
    app->params.joint2_locked = 0;

    app->ui_th1_deg = 120.0f;
    app->ui_th2_deg = -10.0f;
    app->ui_om1_deg = 0.0f;
    app->ui_om2_deg = 0.0f;
    app->ui_rev_T   = 5.0f;

    app->integ            = INTEG_GL_IRK4;
    app->dt               = 0.002;
    app->paused           = 0;
    app->speed_mult       = 1;
    app->show_ref_ghost   = 1;
    app->active_val_tab   = 0;
    app->telem_plot_mode  = 1; /* Mostrar grafica de trayectorias al abrir */
    app->traj_show[0]     = 1; /* Azul (m1) */
    app->traj_show[1]     = 1; /* Rojo (m2) */
    app->traj_show[2]     = 1; /* Gemelo 1 (ref m1) */
    app->traj_show[3]     = 1; /* Gemelo 2 (ref m2) */
    app->traj_wrap_angles = 1; /* [-180, +180] deg por defecto */

    validator_init(&app->validator);
    app_state_reset(app);
}

static void launch_validation(AppState *app, ValidationMode mode, int short_arm)
{
    validator_start(&app->validator, mode, &app->params, &app->estado_inicial,
                    app->dt, (double)app->ui_rev_T, short_arm);
    app->ui_th1_deg = (float)(app->estado_inicial.y[0] * 180.0 / M_PI);
    app->ui_om1_deg = (float)(app->estado_inicial.y[1] * 180.0 / M_PI);
    app->ui_th2_deg = (float)(app->estado_inicial.y[2] * 180.0 / M_PI);
    app->ui_om2_deg = (float)(app->estado_inicial.y[3] * 180.0 / M_PI);

    app->estado = app->estado_inicial;
    app->error_safe_banner = 0;
    app->trail_count = 0;
    app->trail_head  = 0;
    app->paused      = 0;

    telemetry_init(&app->telem, &app->estado, &app->params);
    app_state_push_trail(app);
}

/* ============================================================================
 * Tema visual cientifico oscuro (Nuklear)
 * ============================================================================ */

void ui_apply_theme(struct nk_context *ctx)
{
    struct nk_color table[NK_COLOR_COUNT];
    table[NK_COLOR_TEXT]                    = nk_rgba(225, 232, 240, 255);
    table[NK_COLOR_WINDOW]                  = nk_rgba(20,  26,  36,  255);
    table[NK_COLOR_HEADER]                  = nk_rgba(28,  38,  52,  255);
    table[NK_COLOR_BORDER]                  = nk_rgba(52,  66,  86,  255);
    table[NK_COLOR_BUTTON]                  = nk_rgba(38,  52,  72,  255);
    table[NK_COLOR_BUTTON_HOVER]            = nk_rgba(54,  76,  106, 255);
    table[NK_COLOR_BUTTON_ACTIVE]           = nk_rgba(34,  118, 178, 255);
    table[NK_COLOR_TOGGLE]                  = nk_rgba(45,  58,  78,  255);
    table[NK_COLOR_TOGGLE_HOVER]            = nk_rgba(62,  82,  110, 255);
    table[NK_COLOR_TOGGLE_CURSOR]           = nk_rgba(56,  189, 248, 255);
    table[NK_COLOR_SELECT]                  = nk_rgba(30,  40,  56,  255);
    table[NK_COLOR_SELECT_ACTIVE]           = nk_rgba(34,  118, 178, 255);
    table[NK_COLOR_SLIDER]                  = nk_rgba(32,  42,  58,  255);
    table[NK_COLOR_SLIDER_CURSOR]           = nk_rgba(56,  189, 248, 255);
    table[NK_COLOR_SLIDER_CURSOR_HOVER]     = nk_rgba(96,  208, 255, 255);
    table[NK_COLOR_SLIDER_CURSOR_ACTIVE]    = nk_rgba(14,  165, 233, 255);
    table[NK_COLOR_PROPERTY]                = nk_rgba(30,  40,  55,  255);
    table[NK_COLOR_EDIT]                    = nk_rgba(24,  32,  46,  255);
    table[NK_COLOR_EDIT_CURSOR]             = nk_rgba(225, 232, 240, 255);
    table[NK_COLOR_COMBO]                   = nk_rgba(32,  42,  58,  255);
    table[NK_COLOR_CHART]                   = nk_rgba(14,  19,  27,  255);
    table[NK_COLOR_CHART_COLOR]             = nk_rgba(56,  189, 248, 255);
    table[NK_COLOR_CHART_COLOR_HIGHLIGHT]   = nk_rgba(251, 191, 36,  255);
    table[NK_COLOR_SCROLLBAR]               = nk_rgba(24,  32,  44,  255);
    table[NK_COLOR_SCROLLBAR_CURSOR]        = nk_rgba(64,  82,  108, 255);
    table[NK_COLOR_SCROLLBAR_CURSOR_HOVER]  = nk_rgba(84,  106, 138, 255);
    table[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = nk_rgba(56,  189, 248, 255);
    table[NK_COLOR_TAB_HEADER]              = nk_rgba(28,  38,  52,  255);
    nk_style_from_table(ctx, table);

    ctx->style.window.padding = nk_vec2(8, 6);
    ctx->style.window.spacing = nk_vec2(5, 4);
    ctx->style.button.rounding = 4.0f;
}

/* ============================================================================
 * Renderizado SDL2 del Canvas del Pendulo (lado izquierdo superior)
 * ============================================================================ */

static void draw_filled_circle(SDL_Renderer *r, int cx, int cy, int rad)
{
    for (int dy = -rad; dy <= rad; dy++) {
        int dx = (int)sqrt((double)(rad * rad - dy * dy));
        SDL_RenderDrawLine(r, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

static void draw_thick_line(SDL_Renderer *r, int x0, int y0, int x1, int y1)
{
    SDL_RenderDrawLine(r, x0, y0, x1, y1);
    SDL_RenderDrawLine(r, x0 + 1, y0, x1 + 1, y1);
    SDL_RenderDrawLine(r, x0, y0 + 1, x1, y1 + 1);
}

void ui_render_pendulum_canvas(SDL_Renderer *renderer, const AppState *app,
                               SDL_Rect rect)
{
    /* Fondo del canvas */
    SDL_SetRenderDrawColor(renderer, 14, 19, 27, 255);
    SDL_RenderFillRect(renderer, &rect);

    /* Marco sutil */
    SDL_SetRenderDrawColor(renderer, 52, 66, 86, 255);
    SDL_RenderDrawRect(renderer, &rect);

    SDL_RenderSetClipRect(renderer, &rect);

    int cx = rect.x + rect.w / 2;
    int cy = rect.y + (int)(rect.h * 0.44);

    double l_tot = app->params.l1 + app->params.l2;
    if (l_tot < 0.2) l_tot = 0.2;
    double min_dim = (double)((rect.w < rect.h) ? rect.w : rect.h);
    double scale   = (0.41 * min_dim) / l_tot;

    /* Rejilla sutil */
    SDL_SetRenderDrawColor(renderer, 26, 34, 48, 255);
    int step_px = (int)(0.5 * scale);
    if (step_px < 24) step_px = 24;
    for (int x = cx; x < rect.x + rect.w; x += step_px)
        SDL_RenderDrawLine(renderer, x, rect.y, x, rect.y + rect.h);
    for (int x = cx - step_px; x > rect.x; x -= step_px)
        SDL_RenderDrawLine(renderer, x, rect.y, x, rect.y + rect.h);
    for (int y = cy; y < rect.y + rect.h; y += step_px)
        SDL_RenderDrawLine(renderer, rect.x, y, rect.x + rect.w, y);
    for (int y = cy - step_px; y > rect.y; y -= step_px)
        SDL_RenderDrawLine(renderer, rect.x, y, rect.x + rect.w, y);

    /* Ejes centrales */
    SDL_SetRenderDrawColor(renderer, 42, 54, 74, 255);
    SDL_RenderDrawLine(renderer, cx, rect.y, cx, rect.y + rect.h);
    SDL_RenderDrawLine(renderer, rect.x, cy, rect.x + rect.w, cy);

    /* Estelas */
    if (app->validator.mode == VMODE_REVERSIBILITY) {
        /* Traza de IDA (azul cian) */
        SDL_SetRenderDrawColor(renderer, 56, 189, 248, 200);
        for (int i = 1; i < app->validator.rev_fwd_count; i++) {
            int ax = cx + (int)(app->validator.rev_fwd_x[i - 1] * scale);
            int ay = cy - (int)(app->validator.rev_fwd_y[i - 1] * scale);
            int bx = cx + (int)(app->validator.rev_fwd_x[i] * scale);
            int by = cy - (int)(app->validator.rev_fwd_y[i] * scale);
            SDL_RenderDrawLine(renderer, ax, ay, bx, by);
        }
        /* Traza de VUELTA (verde esmeralda superpuesta) */
        SDL_SetRenderDrawColor(renderer, 52, 211, 153, 255);
        for (int i = 1; i < app->validator.rev_bwd_count; i++) {
            int ax = cx + (int)(app->validator.rev_bwd_x[i - 1] * scale);
            int ay = cy - (int)(app->validator.rev_bwd_y[i - 1] * scale);
            int bx = cx + (int)(app->validator.rev_bwd_x[i] * scale);
            int by = cy - (int)(app->validator.rev_bwd_y[i] * scale);
            SDL_RenderDrawLine(renderer, ax, ay, bx, by);
        }
    } else if (app->trail_count > 1) {
        int start = (app->trail_head - app->trail_count + TRAIL_CAP) % TRAIL_CAP;
        for (int i = 1; i < app->trail_count; i++) {
            int i0 = (start + i - 1) % TRAIL_CAP;
            int i1 = (start + i) % TRAIL_CAP;
            int alpha = 35 + (180 * i) / app->trail_count;
            SDL_SetRenderDrawColor(renderer, 96, 165, 250, (Uint8)alpha);
            int ax = cx + (int)(app->trail_x[i0] * scale);
            int ay = cy - (int)(app->trail_y[i0] * scale);
            int bx = cx + (int)(app->trail_x[i1] * scale);
            int by = cy - (int)(app->trail_y[i1] * scale);
            SDL_RenderDrawLine(renderer, ax, ay, bx, by);
        }
    }

    /* Gemelo de referencia (dt/2) como fantasma para visualizar basura de trayectoria */
    if (app->show_ref_ghost && app->validator.mode != VMODE_REVERSIBILITY &&
        physics_estado_finito(&app->telem.y_ref)) {
        double rx1, ry1, rx2, ry2;
        physics_posiciones_xy(&app->telem.y_ref, &app->params, &rx1, &ry1, &rx2, &ry2);
        int g1x = cx + (int)(rx1 * scale), g1y = cy - (int)(ry1 * scale);
        int g2x = cx + (int)(rx2 * scale), g2y = cy - (int)(ry2 * scale);

        SDL_SetRenderDrawColor(renderer, 251, 191, 36, 110);
        SDL_RenderDrawLine(renderer, cx, cy, g1x, g1y);
        if (app->params.l2 > 1e-6) {
            SDL_RenderDrawLine(renderer, g1x, g1y, g2x, g2y);
        }
        draw_filled_circle(renderer, g1x, g1y, 7);
        if (app->params.l2 > 1e-6) {
            draw_filled_circle(renderer, g2x, g2y, 7);
        }
    }

    /* Pendulo principal */
    double x1, y1, x2, y2;
    physics_posiciones_xy(&app->estado, &app->params, &x1, &y1, &x2, &y2);
    int p1x = cx + (int)(x1 * scale), p1y = cy - (int)(y1 * scale);
    int p2x = cx + (int)(x2 * scale), p2y = cy - (int)(y2 * scale);

    /* Brazos */
    SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    draw_thick_line(renderer, cx, cy, p1x, p1y);
    if (app->params.l2 > 1e-6) {
        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        draw_thick_line(renderer, p1x, p1y, p2x, p2y);
    }

    /* Pivote */
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    draw_filled_circle(renderer, cx, cy, 5);

    /* Masa 1 (azul electrico) */
    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    draw_filled_circle(renderer, p1x, p1y, 10);

    /* Masa 2 (coral; mas pequena si m2==0) */
    if (app->params.l2 > 1e-6) {
        if (app->params.m2 <= 1e-12) {
            SDL_SetRenderDrawColor(renderer, 148, 163, 184, 180);
            draw_filled_circle(renderer, p2x, p2y, 5);
        } else {
            SDL_SetRenderDrawColor(renderer, 248, 113, 113, 255);
            draw_filled_circle(renderer, p2x, p2y, 10);
        }
    }

    SDL_RenderSetClipRect(renderer, NULL);
}

/* ============================================================================
 * Graficas vectoriales custom dentro de paneles Nuklear
 * ============================================================================ */

static struct nk_color health_color(ModelHealth h)
{
    switch (h) {
        case HEALTH_RELIABLE:     return nk_rgb(34,  197, 94);
        case HEALTH_DEGRADED:     return nk_rgb(245, 158, 11);
        case HEALTH_CHAOTIC_LOST: return nk_rgb(239, 68,  68);
        case HEALTH_CONVERGED:    return nk_rgb(56,  189, 248);
        default:                  return nk_rgb(148, 163, 184);
    }
}

static struct nk_color val_status_color(ValStatus s)
{
    switch (s) {
        case VAL_PASS:    return nk_rgb(34,  197, 94);
        case VAL_WARN:    return nk_rgb(245, 158, 11);
        case VAL_FAIL:    return nk_rgb(239, 68,  68);
        case VAL_RUNNING: return nk_rgb(56,  189, 248);
        default:          return nk_rgb(148, 163, 184);
    }
}

/* Grafica de serie temporal en anillo (ring buffer) con linea de umbral opcional */
static void draw_ring_plot(struct nk_context *ctx, float height,
                           const float *ring1, int count, int head, int cap,
                           struct nk_color col1,
                           const float *ring2, struct nk_color col2,
                           float ymin, float ymax,
                           int has_thresh, float thresh_y, struct nk_color thresh_col,
                           const char *title)
{
    nk_layout_row_dynamic(ctx, height, 1);
    struct nk_rect bounds;
    if (nk_widget(&bounds, ctx) == NK_WIDGET_INVALID) return;

    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    nk_fill_rect(canvas, bounds, 4.0f, nk_rgb(12, 16, 24));
    nk_stroke_rect(canvas, bounds, 4.0f, 1.0f, nk_rgb(48, 62, 82));

    float pad_l = 6.0f, pad_r = 6.0f, pad_t = 18.0f, pad_b = 6.0f;
    float pw = bounds.w - pad_l - pad_r;
    float ph = bounds.h - pad_t - pad_b;
    if (pw < 10.0f || ph < 10.0f) return;

    /* Titulo */
    struct nk_rect trect = nk_rect(bounds.x + 6, bounds.y + 2, bounds.w - 12, 15);
    nk_draw_text(canvas, trect, title, (int)strlen(title),
                 ctx->style.font, nk_rgba(0, 0, 0, 0), nk_rgb(180, 195, 215));

    float span = ymax - ymin;
    if (span < 1e-6f) span = 1.0f;

    /* Linea de umbral */
    if (has_thresh && thresh_y >= ymin && thresh_y <= ymax) {
        float ny = (thresh_y - ymin) / span;
        float py = bounds.y + pad_t + ph * (1.0f - ny);
        nk_stroke_line(canvas, bounds.x + pad_l, py, bounds.x + pad_l + pw, py, 1.5f, thresh_col);
    }

    if (count < 2) return;
    int start = (head - count + cap) % cap;

    const float *series[2] = {ring1, ring2};
    struct nk_color cols[2] = {col1, col2};

    for (int s = 0; s < 2; s++) {
        if (!series[s]) continue;
        for (int i = 1; i < count; i++) {
            int i0 = (start + i - 1) % cap;
            int i1 = (start + i) % cap;
            float v0 = series[s][i0];
            float v1 = series[s][i1];
            if (v0 < ymin) v0 = ymin;
            if (v0 > ymax) v0 = ymax;
            if (v1 < ymin) v1 = ymin;
            if (v1 > ymax) v1 = ymax;

            float x0 = bounds.x + pad_l + pw * ((float)(i - 1) / (float)(count - 1));
            float x1 = bounds.x + pad_l + pw * ((float)i       / (float)(count - 1));
            float y0 = bounds.y + pad_t + ph * (1.0f - (v0 - ymin) / span);
            float y1 = bounds.y + pad_t + ph * (1.0f - (v1 - ymin) / span);
            nk_stroke_line(canvas, x0, y0, x1, y1, 1.8f, cols[s]);
        }
    }
}

static float wrap_deg_180(float deg)
{
    double rad = (double)deg * (M_PI / 180.0);
    return (float)(physics_wrap_angle(rad) * (180.0 / M_PI));
}

/* Grafica multi-curva (0..4 trayectorias) de theta(t) vs t = sum(dt) */
static void draw_multi_traj_plot(struct nk_context *ctx, float height,
                                 const Telemetry *tm, double dt,
                                 const int show[4], int wrap_angles)
{
    nk_layout_row_dynamic(ctx, height, 1);
    struct nk_rect bounds;
    if (nk_widget(&bounds, ctx) == NK_WIDGET_INVALID) return;

    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    nk_fill_rect(canvas, bounds, 4.0f, nk_rgb(12, 16, 24));
    nk_stroke_rect(canvas, bounds, 4.0f, 1.0f, nk_rgb(48, 62, 82));

    float pad_l = 48.0f, pad_r = 10.0f, pad_t = 20.0f, pad_b = 18.0f;
    float pw = bounds.w - pad_l - pad_r;
    float ph = bounds.h - pad_t - pad_b;
    if (pw < 20.0f || ph < 20.0f) return;

    int active_count = 0;
    for (int s = 0; s < 4; s++) {
        if (show[s]) active_count++;
    }

    char title[160];
    snprintf(title, sizeof(title),
             "Trayectorias theta(t) vs t=sum(dt) [dt=%.4f s | %s | %d/4 activas]",
             dt, wrap_angles ? "+-180 deg" : "Continuo deg", active_count);
    nk_draw_text(canvas, nk_rect(bounds.x + 6, bounds.y + 2, bounds.w - 12, 16),
                 title, (int)strlen(title), ctx->style.font,
                 nk_rgba(0, 0, 0, 0), nk_rgb(190, 205, 225));

    if (active_count == 0) {
        const char *msg = "Ninguna trayectoria seleccionada (0/4) — activa al menos una arriba.";
        nk_draw_text(canvas, nk_rect(bounds.x + 14, bounds.y + bounds.h * 0.48f, bounds.w - 28, 18),
                     msg, (int)strlen(msg), ctx->style.font,
                     nk_rgba(0, 0, 0, 0), nk_rgb(148, 163, 184));
        return;
    }

    int count = tm->hist_count;
    int cap   = TELEM_HIST_CAP;
    int head  = tm->hist_head;
    if (count < 2) {
        const char *msg = "Avanza la simulacion (Play / +1 Paso) para trazar las trayectorias...";
        nk_draw_text(canvas, nk_rect(bounds.x + 14, bounds.y + bounds.h * 0.48f, bounds.w - 28, 18),
                     msg, (int)strlen(msg), ctx->style.font,
                     nk_rgba(0, 0, 0, 0), nk_rgb(148, 163, 184));
        return;
    }

    const float *series[4] = {
        tm->hist_th1_deg,
        tm->hist_th2_deg,
        tm->hist_ref_th1_deg,
        tm->hist_ref_th2_deg
    };
    const struct nk_color cols[4] = {
        nk_rgb(56,  189, 248), /* 0: Azul (m1) */
        nk_rgb(248, 113, 113), /* 1: Rojo (m2) */
        nk_rgb(251, 191, 36),  /* 2: Gemelo 1 (ref m1) */
        nk_rgb(192, 132, 252)  /* 3: Gemelo 2 (ref m2) */
    };
    const float thick[4] = {2.4f, 2.4f, 1.8f, 1.8f};

    int start = (head - count + cap) % cap;
    int last  = (start + count - 1) % cap;
    float t_min = tm->hist_t[start];
    float t_max = tm->hist_t[last];
    float t_span = t_max - t_min;
    int use_time_x = (t_span > 1e-6f);

    /* Rango vertical Y */
    float ymin = -180.0f;
    float ymax =  180.0f;
    if (!wrap_angles) {
        int has_val = 0;
        float lo = 0.0f, hi = 0.0f;
        for (int s = 0; s < 4; s++) {
            if (!show[s]) continue;
            for (int i = 0; i < count; i++) {
                float v = series[s][(start + i) % cap];
                if (!isfinite(v)) continue;
                if (!has_val) {
                    lo = hi = v;
                    has_val = 1;
                } else {
                    if (v < lo) lo = v;
                    if (v > hi) hi = v;
                }
            }
        }
        if (!has_val) {
            ymin = -10.0f;
            ymax =  10.0f;
        } else {
            float sp = hi - lo;
            if (sp < 10.0f) {
                float mid = 0.5f * (lo + hi);
                ymin = mid - 5.0f;
                ymax = mid + 5.0f;
            } else {
                float margin = 0.10f * sp;
                ymin = lo - margin;
                ymax = hi + margin;
            }
        }
    }
    float yspan = ymax - ymin;
    if (yspan < 1e-6f) yspan = 1.0f;

    float x_left  = bounds.x + pad_l;
    float x_right = bounds.x + pad_l + pw;
    float y_top   = bounds.y + pad_t;
    float y_bot   = bounds.y + pad_t + ph;

    /* Rejilla horizontal + etiquetas Y */
    for (int g = 0; g <= 4; g++) {
        float frac = (float)g / 4.0f;
        float gy = y_top + ph * frac;
        nk_stroke_line(canvas, x_left, gy, x_right, gy, 1.0f, nk_rgb(24, 32, 46));
        if (g == 0 || g == 2 || g == 4) {
            float val = ymax - frac * yspan;
            char ylbl[24];
            snprintf(ylbl, sizeof(ylbl), "%.0f", val);
            nk_draw_text(canvas, nk_rect(bounds.x + 2, gy - 7.0f, pad_l - 6.0f, 14.0f),
                         ylbl, (int)strlen(ylbl), ctx->style.font,
                         nk_rgba(0, 0, 0, 0), nk_rgb(130, 148, 170));
        }
    }

    /* Rejilla vertical + etiquetas eje X (tiempo transcurrido t = sum dt) */
    for (int g = 0; g <= 4; g++) {
        float frac = (float)g / 4.0f;
        float gx = x_left + pw * frac;
        nk_stroke_line(canvas, gx, y_top, gx, y_bot, 1.0f, nk_rgb(24, 32, 46));
    }
    {
        char xl0[24], xlm[24], xl1[24];
        snprintf(xl0, sizeof(xl0), "%.1fs", t_min);
        snprintf(xlm, sizeof(xlm), "%.1fs", 0.5f * (t_min + t_max));
        snprintf(xl1, sizeof(xl1), "%.1fs", t_max);
        nk_draw_text(canvas, nk_rect(x_left, y_bot + 2.0f, 52.0f, 14.0f),
                     xl0, (int)strlen(xl0), ctx->style.font,
                     nk_rgba(0, 0, 0, 0), nk_rgb(130, 148, 170));
        nk_draw_text(canvas, nk_rect(x_left + pw * 0.5f - 22.0f, y_bot + 2.0f, 52.0f, 14.0f),
                     xlm, (int)strlen(xlm), ctx->style.font,
                     nk_rgba(0, 0, 0, 0), nk_rgb(130, 148, 170));
        nk_draw_text(canvas, nk_rect(x_right - 44.0f, y_bot + 2.0f, 44.0f, 14.0f),
                     xl1, (int)strlen(xl1), ctx->style.font,
                     nk_rgba(0, 0, 0, 0), nk_rgb(130, 148, 170));
    }

    /* Linea de equilibrio 0 deg */
    if (ymin <= 0.0f && ymax >= 0.0f) {
        float y0 = y_top + ph * (1.0f - (0.0f - ymin) / yspan);
        nk_stroke_line(canvas, x_left, y0, x_right, y0, 1.2f, nk_rgb(62, 78, 102));
    }

    /* Curvas seleccionadas: primero principal (solidas), encima gemelo (segmentadas) */
    for (int s = 0; s < 4; s++) {
        if (!show[s]) continue;
        int is_twin = (s >= 2);
        for (int i = 1; i < count; i++) {
            /* Patron segmentado con fase desfasada para distinguir Gemelo 1 y Gemelo 2 */
            if (is_twin) {
                int phase = (s == 2) ? (i % 3) : ((i + 1) % 3);
                if (phase == 0) continue;
            }
            int i0 = (start + i - 1) % cap;
            int i1 = (start + i) % cap;
            float v0 = series[s][i0];
            float v1 = series[s][i1];
            if (!isfinite(v0) || !isfinite(v1)) continue;

            if (wrap_angles) {
                v0 = wrap_deg_180(v0);
                v1 = wrap_deg_180(v1);
                /* Corte limpio de rama al cruzar +-180 deg (sin rayas verticales falsas) */
                if (fabsf(v1 - v0) > 180.0f) continue;
            }

            if (v0 < ymin) v0 = ymin;
            if (v0 > ymax) v0 = ymax;
            if (v1 < ymin) v1 = ymin;
            if (v1 > ymax) v1 = ymax;

            float fx0 = use_time_x ? ((tm->hist_t[i0] - t_min) / t_span)
                                   : ((float)(i - 1) / (float)(count - 1));
            float fx1 = use_time_x ? ((tm->hist_t[i1] - t_min) / t_span)
                                   : ((float)i       / (float)(count - 1));
            if (fx0 < 0.0f) fx0 = 0.0f;
            if (fx0 > 1.0f) fx0 = 1.0f;
            if (fx1 < 0.0f) fx1 = 0.0f;
            if (fx1 > 1.0f) fx1 = 1.0f;

            float x0 = x_left + pw * fx0;
            float x1 = x_left + pw * fx1;
            float y0 = y_top  + ph * (1.0f - (v0 - ymin) / yspan);
            float y1 = y_top  + ph * (1.0f - (v1 - ymin) / yspan);
            nk_stroke_line(canvas, x0, y0, x1, y1, thick[s], cols[s]);
        }
    }
}

/* Grafica del espectro FFT con marcadores verticales exactos en f_minus y f_plus */
static void draw_fft_plot(struct nk_context *ctx, float height, const ValidatorState *vs)
{
    nk_layout_row_dynamic(ctx, height, 1);
    struct nk_rect bounds;
    if (nk_widget(&bounds, ctx) == NK_WIDGET_INVALID) return;

    struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
    nk_fill_rect(canvas, bounds, 4.0f, nk_rgb(12, 16, 24));
    nk_stroke_rect(canvas, bounds, 4.0f, 1.0f, nk_rgb(48, 62, 82));

    float pad_l = 8.0f, pad_r = 8.0f, pad_t = 18.0f, pad_b = 8.0f;
    float pw = bounds.w - pad_l - pad_r;
    float ph = bounds.h - pad_t - pad_b;
    if (pw < 10.0f || ph < 10.0f) return;

    float f_max = (float)(vs->f_plus_teor * 2.2);
    if (f_max < 2.0f) f_max = 2.0f;

    char title[128];
    snprintf(title, sizeof(title),
             "Espectro FFT [0..%.2f Hz] | Lineas verdes = f- (%.3f) y f+ (%.3f Hz) teoricas",
             f_max, vs->f_minus_teor, vs->f_plus_teor);
    nk_draw_text(canvas, nk_rect(bounds.x + 6, bounds.y + 2, bounds.w - 12, 15),
                 title, (int)strlen(title), ctx->style.font,
                 nk_rgba(0, 0, 0, 0), nk_rgb(180, 195, 215));

    /* Marcadores teoricos exactos */
    double f_teor[2] = {vs->f_minus_teor, vs->f_plus_teor};
    for (int m = 0; m < 2; m++) {
        if (f_teor[m] > 0.0 && f_teor[m] <= (double)f_max) {
            float fx = bounds.x + pad_l + pw * ((float)f_teor[m] / f_max);
            nk_stroke_line(canvas, fx, bounds.y + pad_t, fx, bounds.y + pad_t + ph,
                           2.0f, nk_rgb(34, 197, 94));
        }
    }

    if (!vs->fft_ready) {
        const char *msg = "Esperando muestras FFT (usa Velocidad 10x para captura rapida)...";
        nk_draw_text(canvas, nk_rect(bounds.x + 14, bounds.y + bounds.h * 0.48f, bounds.w - 28, 18),
                     msg, (int)strlen(msg), ctx->style.font,
                     nk_rgba(0, 0, 0, 0), nk_rgb(148, 163, 184));
        return;
    }

    int half = vs->fft_ready / 2;
    for (int k = 1; k < half; k++) {
        if (vs->fft_freqs[k] > f_max) break;
        float x0 = bounds.x + pad_l + pw * (vs->fft_freqs[k - 1] / f_max);
        float x1 = bounds.x + pad_l + pw * (vs->fft_freqs[k]     / f_max);
        float y0 = bounds.y + pad_t + ph * (1.0f - vs->fft_mag[k - 1]);
        float y1 = bounds.y + pad_t + ph * (1.0f - vs->fft_mag[k]);
        nk_stroke_line(canvas, x0, y0, x1, y1, 2.0f, nk_rgb(56, 189, 248));
    }
}

/* ============================================================================
 * Construccion de Paneles Nuklear
 * ============================================================================ */

void ui_build_nuklear(struct nk_context *ctx, AppState *app, int win_w, int win_h)
{
    int left_w  = (int)(win_w * 0.45f);
    int right_x = left_w;
    int right_w = win_w - left_w;

    int canvas_h = (int)(win_h * 0.56f);
    int ctrl_y   = canvas_h;
    int ctrl_h   = win_h - canvas_h;

    int telem_h = (int)(win_h * 0.45f);
    int val_y   = telem_h;
    int val_h   = win_h - telem_h;

    nk_flags scroll_flags = NK_WINDOW_BORDER | NK_WINDOW_TITLE;

    /* ------------------------------------------------------------------------
     * 0. Banner superior compacto sobre el canvas (HUD de estado)
     * ------------------------------------------------------------------------ */
    if (nk_begin(ctx, "CanvasHUD", nk_rect(8, 8, (float)(left_w - 16), 36),
                 NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BORDER)) {
        nk_layout_row_begin(ctx, NK_STATIC, 22, 3);
        char buf[160];
        nk_layout_row_push(ctx, (float)(left_w - 230));
        snprintf(buf, sizeof(buf), "t = %.2f s | %s | dt = %.4f s (sub:%d)",
                 app->telem.t, integrator_name(app->integ), app->dt,
                 app->telem.last_substeps > 0 ? app->telem.last_substeps : 1);
        nk_label(ctx, buf, NK_TEXT_LEFT);

        nk_layout_row_push(ctx, 195);
        nk_label_colored(ctx, telemetry_health_label(app->telem.health),
                         NK_TEXT_RIGHT, health_color(app->telem.health));
        nk_layout_row_end(ctx);
    }
    nk_end(ctx);

    /* ------------------------------------------------------------------------
     * 1. Panel Inferior Izquierdo: Controles y Parametros Fisicos
     * ------------------------------------------------------------------------ */
    if (nk_begin(ctx, "Controles y Parametros del Modelo",
                 nk_rect(0, (float)ctrl_y, (float)left_w, (float)ctrl_h), scroll_flags)) {

        if (app->error_safe_banner) {
            nk_layout_row_dynamic(ctx, 22, 1);
            nk_label_colored(ctx, "ALERTA: NaN/Inf detectado -> Auto-pausa de seguridad. Pulsa Reiniciar.",
                             NK_TEXT_LEFT, nk_rgb(239, 68, 68));
        }

        /* Reproduccion */
        nk_layout_row_dynamic(ctx, 26, 5);
        if (nk_button_label(ctx, app->paused ? "Play" : "Pausa")) {
            app->paused = !app->paused;
        }
        if (nk_button_label(ctx, "+1 Paso")) {
            app->paused = 1;
            app->step_once = 1;
        }
        if (nk_button_label(ctx, "Reiniciar")) {
            app->validator.mode   = VMODE_NONE;
            app->validator.status = VAL_IDLE;
            app_state_reset(app);
        }
        char sp_lbl[24];
        snprintf(sp_lbl, sizeof(sp_lbl), "Vel: %dx", app->speed_mult);
        if (nk_button_label(ctx, sp_lbl)) {
            if (app->speed_mult == 1) app->speed_mult = 2;
            else if (app->speed_mult == 2) app->speed_mult = 5;
            else if (app->speed_mult == 5) app->speed_mult = 10;
            else app->speed_mult = 1;
        }
        nk_checkbox_label(ctx, "Gemelo Ref", &app->show_ref_ghost);

        /* Selector de integrador */
        nk_layout_row_dynamic(ctx, 22, 4);
        nk_label(ctx, "Integrador:", NK_TEXT_LEFT);
        if (nk_option_label(ctx, "Euler O1", app->integ == INTEG_EULER)) {
            app->integ = INTEG_EULER;
        }
        if (nk_option_label(ctx, "RK4 O4", app->integ == INTEG_RK4)) {
            app->integ = INTEG_RK4;
        }
        if (nk_option_label(ctx, "GL-IRK4 Simp", app->integ == INTEG_GL_IRK4)) {
            app->integ = INTEG_GL_IRK4;
        }

        /* Paso temporal dt */
        nk_layout_row_dynamic(ctx, 22, 5);
        nk_label(ctx, "Paso dt (s):", NK_TEXT_LEFT);
        const double dts[4] = {0.01, 0.005, 0.002, 0.001};
        const char *dt_lbls[4] = {"0.01", "0.005", "0.002", "0.001"};
        for (int i = 0; i < 4; i++) {
            if (nk_option_label(ctx, dt_lbls[i], fabs(app->dt - dts[i]) < 1e-6)) {
                app->dt = dts[i];
            }
        }

        /* Presets rapidos */
        nk_layout_row_dynamic(ctx, 24, 3);
        if (nk_button_label(ctx, "Preset Caotico (b=0)")) {
            app->params.b1 = 0.0; app->params.b2 = 0.0;
            app->params.m1 = 1.0; app->params.m2 = 1.0;
            app->params.l1 = 1.0; app->params.l2 = 1.0;
            app->params.joint2_locked = 0;
            app->ui_th1_deg = 120.0f; app->ui_th2_deg = -10.0f;
            app->ui_om1_deg = 0.0f;   app->ui_om2_deg = 0.0f;
            app->validator.mode = VMODE_NONE;
            app_state_reset(app);
        }
        if (nk_button_label(ctx, "Preset Disipativo (b=0.5)")) {
            app->params.b1 = 0.5; app->params.b2 = 0.5;
            app->params.m1 = 1.0; app->params.m2 = 1.0;
            app->params.l1 = 1.0; app->params.l2 = 1.0;
            app->params.joint2_locked = 0;
            app->ui_th1_deg = 90.0f; app->ui_th2_deg = -30.0f;
            app->ui_om1_deg = 0.0f;  app->ui_om2_deg = 0.0f;
            app->validator.mode = VMODE_NONE;
            app_state_reset(app);
        }
        if (nk_button_label(ctx, "Preset Pequenos (<5 deg)")) {
            app->params.b1 = 0.0; app->params.b2 = 0.0;
            app->params.m1 = 1.0; app->params.m2 = 1.0;
            app->params.l1 = 1.0; app->params.l2 = 1.0;
            app->params.joint2_locked = 0;
            app->ui_th1_deg = 3.0f; app->ui_th2_deg = 0.0f;
            app->ui_om1_deg = 0.0f; app->ui_om2_deg = 0.0f;
            app->validator.mode = VMODE_NONE;
            app_state_reset(app);
        }

        /* Parametros fisicos editables */
        int changed = 0;
        nk_layout_row_dynamic(ctx, 22, 2);
        double old_val;

        old_val = app->params.m1;
        app->params.m1 = nk_propertyd(ctx, "m1 (kg)", 0.1, app->params.m1, 10.0, 0.1, 0.05f);
        if (old_val != app->params.m1) changed = 1;

        old_val = app->params.m2;
        app->params.m2 = nk_propertyd(ctx, "m2 (kg)", 0.0, app->params.m2, 10.0, 0.1, 0.05f);
        if (old_val != app->params.m2) changed = 1;

        old_val = app->params.l1;
        app->params.l1 = nk_propertyd(ctx, "l1 (m)", 0.2, app->params.l1, 5.0, 0.1, 0.05f);
        if (old_val != app->params.l1) changed = 1;

        old_val = app->params.l2;
        double min_l2 = app->params.joint2_locked ? 0.0 : 0.01;
        app->params.l2 = nk_propertyd(ctx, "l2 (m)", min_l2, app->params.l2, 5.0, 0.05, 0.02f);
        if (old_val != app->params.l2) changed = 1;

        old_val = app->params.b1;
        app->params.b1 = nk_propertyd(ctx, "b1 (fric)", 0.0, app->params.b1, 5.0, 0.05, 0.02f);
        if (old_val != app->params.b1) changed = 1;

        old_val = app->params.b2;
        app->params.b2 = nk_propertyd(ctx, "b2 (fric)", 0.0, app->params.b2, 5.0, 0.05, 0.02f);
        if (old_val != app->params.b2) changed = 1;

        float old_f = app->ui_th1_deg;
        app->ui_th1_deg = nk_propertyf(ctx, "th1_0 (deg)", -180.0f, app->ui_th1_deg, 180.0f, 5.0f, 1.0f);
        if (old_f != app->ui_th1_deg) changed = 1;

        old_f = app->ui_th2_deg;
        app->ui_th2_deg = nk_propertyf(ctx, "th2_0 (deg)", -180.0f, app->ui_th2_deg, 180.0f, 5.0f, 1.0f);
        if (old_f != app->ui_th2_deg) changed = 1;

        int old_lock = app->params.joint2_locked;
        nk_checkbox_label(ctx, "Bloquear 2a articulacion", &app->params.joint2_locked);
        if (old_lock != app->params.joint2_locked) changed = 1;

        old_val = app->params.g;
        app->params.g = nk_propertyd(ctx, "g (m/s^2)", 0.5, app->params.g, 30.0, 0.1, 0.05f);
        if (old_val != app->params.g) changed = 1;

        if (changed) {
            app->validator.mode = VMODE_NONE;
            app_state_reset(app);
        }
    }
    nk_end(ctx);

    /* ------------------------------------------------------------------------
     * 2. Panel Superior Derecho: Telemetria de Basura Numerica y Horizonte
     * ------------------------------------------------------------------------ */
    if (nk_begin(ctx, "Telemetria en Tiempo Real: Basura Numerica, Horizonte y Convergencia",
                 nk_rect((float)right_x, 0, (float)right_w, (float)telem_h), scroll_flags)) {

        const Telemetry *tm = &app->telem;
        char line[160];

        /* KPIs principales en 2 columnas */
        nk_layout_row_dynamic(ctx, 20, 2);
        snprintf(line, sizeof(line), "%s: %.3e%% (max %.3e%%)",
                 tm->is_dissipative ? "Balance |E+Q-E0|" : "Deriva |dE/E0|",
                 tm->energy_err_pct, tm->energy_err_pct_max);
        nk_label_colored(ctx, line, NK_TEXT_LEFT,
                         (tm->energy_err_pct_max < 1e-6) ? nk_rgb(34, 197, 94) : nk_rgb(248, 113, 113));

        snprintf(line, sizeof(line), "Basura Trayectoria (vs dt/2): %.3e deg", tm->traj_err_deg);
        nk_label_colored(ctx, line, NK_TEXT_LEFT,
                         (tm->traj_err_deg < tm->thresh_traj_deg) ? nk_rgb(56, 189, 248) : nk_rgb(251, 191, 36));

        nk_layout_row_dynamic(ctx, 20, 2);
        snprintf(line, sizeof(line), "Lyapunov lambda_max: %.3f s^-1 (%s)",
                 tm->lambda_max,
                 (tm->lyap_time < 0.8) ? "midiendo" :
                 (tm->lambda_max > 0.05 ? "CAOTICO" : "REGULAR"));
        nk_label(ctx, line, NK_TEXT_LEFT);

        snprintf(line, sizeof(line), "E = %.4f J (T=%.3f, V=%.3f) | Q_dis=%.3f J",
                 tm->E_now, tm->T_now, tm->V_now, tm->Q_dis_total);
        nk_label(ctx, line, NK_TEXT_LEFT);

        /* Horizonte de validez O Convergencia */
        nk_layout_row_dynamic(ctx, 20, 2);
        if (!tm->is_dissipative) {
            if (tm->t_valid_energy < 0.0)
                snprintf(line, sizeof(line), "Aguante Energetico (<1e-6%%): VIGENTE (%.1f s)", tm->t);
            else
                snprintf(line, sizeof(line), "Aguante Energetico (<1e-6%%): FALLO a t=%.3f s", tm->t_valid_energy);
            nk_label_colored(ctx, line, NK_TEXT_LEFT,
                             (tm->t_valid_energy < 0.0) ? nk_rgb(34, 197, 94) : nk_rgb(239, 68, 68));

            if (tm->t_valid_traj < 0.0) {
                if (tm->t_lyap_horizon > 0.0)
                    snprintf(line, sizeof(line), "Aguante Trayectoria (<1 deg): VIGENTE | Est. Lyap ~%.1f s",
                             tm->t_lyap_horizon);
                else
                    snprintf(line, sizeof(line), "Aguante Trayectoria (<1 deg): VIGENTE (no caotico)");
            } else {
                snprintf(line, sizeof(line), "Aguante Trayectoria (<1 deg): DIVERGIO a t=%.2f s",
                         tm->t_valid_traj);
            }
            nk_label_colored(ctx, line, NK_TEXT_LEFT,
                             (tm->t_valid_traj < 0.0) ? nk_rgb(56, 189, 248) : nk_rgb(245, 158, 11));
        } else {
            if (tm->t_converged < 0.0) {
                double rel = (tm->E_ref > 1e-12) ? (tm->E_now / tm->E_ref * 100.0) : 0.0;
                snprintf(line, sizeof(line), "Convergencia al equilibrio: EN CURSO (E=%.2f%% E0)", rel);
                nk_label_colored(ctx, line, NK_TEXT_LEFT, nk_rgb(251, 191, 36));
            } else {
                snprintf(line, sizeof(line), "Tiempo de Convergencia t_conv = %.2f s (confirmado)",
                         tm->t_converged);
                nk_label_colored(ctx, line, NK_TEXT_LEFT, nk_rgb(34, 197, 94));
            }
            snprintf(line, sizeof(line), "Ventana asentamiento: %.1f s (hold=%.2f s)",
                     tm->settling_window_s, tm->conv_hold_timer);
            nk_label(ctx, line, NK_TEXT_LEFT);
        }

        /* Selector de vista del grafico (U2): Trayectorias vs Basura log10 */
        if (app->telem_plot_mode == 1) {
            nk_layout_row_dynamic(ctx, 22, 5);
            if (nk_button_label(ctx, "[Trayectorias]")) app->telem_plot_mode = 1;
            if (nk_button_label(ctx, "Basura log10"))   app->telem_plot_mode = 0;
            if (nk_button_label(ctx, app->traj_wrap_angles ? "Eje Y: +-180" : "Eje Y: Cont.")) {
                app->traj_wrap_angles = !app->traj_wrap_angles;
            }
            if (nk_button_label(ctx, "Todas (4/4)")) {
                for (int s = 0; s < 4; s++) app->traj_show[s] = 1;
            }
            if (nk_button_label(ctx, "Ninguna (0/4)")) {
                for (int s = 0; s < 4; s++) app->traj_show[s] = 0;
            }

            /* 4 checkboxes individuales con color de su trayectoria y lectura actual */
            const struct nk_color traj_cols[4] = {
                nk_rgb(56,  189, 248), /* Azul (m1) */
                nk_rgb(248, 113, 113), /* Rojo (m2) */
                nk_rgb(251, 191, 36),  /* Gemelo 1 */
                nk_rgb(192, 132, 252)  /* Gemelo 2 */
            };
            const char *traj_names[4] = {"Azul m1", "Rojo m2", "Gemelo 1", "Gemelo 2"};
            float cur_vals[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            if (tm->hist_count > 0) {
                int last_idx = (tm->hist_head - 1 + TELEM_HIST_CAP) % TELEM_HIST_CAP;
                cur_vals[0] = tm->hist_th1_deg[last_idx];
                cur_vals[1] = tm->hist_th2_deg[last_idx];
                cur_vals[2] = tm->hist_ref_th1_deg[last_idx];
                cur_vals[3] = tm->hist_ref_th2_deg[last_idx];
                if (app->traj_wrap_angles) {
                    for (int s = 0; s < 4; s++) {
                        if (isfinite(cur_vals[s])) cur_vals[s] = wrap_deg_180(cur_vals[s]);
                    }
                }
            }

            nk_layout_row_dynamic(ctx, 20, 4);
            for (int s = 0; s < 4; s++) {
                char cb_lbl[40];
                if (isfinite(cur_vals[s])) {
                    snprintf(cb_lbl, sizeof(cb_lbl), "%s (%.0f)", traj_names[s], cur_vals[s]);
                } else {
                    snprintf(cb_lbl, sizeof(cb_lbl), "%s (--)", traj_names[s]);
                }
                nk_style_push_color(ctx, &ctx->style.checkbox.text_normal, traj_cols[s]);
                nk_style_push_color(ctx, &ctx->style.checkbox.text_hover,  traj_cols[s]);
                nk_style_push_color(ctx, &ctx->style.checkbox.text_active, traj_cols[s]);
                nk_style_push_style_item(ctx, &ctx->style.checkbox.cursor_normal,
                                         nk_style_item_color(traj_cols[s]));
                nk_style_push_style_item(ctx, &ctx->style.checkbox.cursor_hover,
                                         nk_style_item_color(traj_cols[s]));
                nk_checkbox_label(ctx, cb_lbl, &app->traj_show[s]);
                nk_style_pop_style_item(ctx);
                nk_style_pop_style_item(ctx);
                nk_style_pop_color(ctx);
                nk_style_pop_color(ctx);
                nk_style_pop_color(ctx);
            }

            float plot_h = (float)telem_h - 170.0f;
            if (plot_h < 105.0f) plot_h = 105.0f;
            draw_multi_traj_plot(ctx, plot_h, tm, app->dt,
                                 app->traj_show, app->traj_wrap_angles);
        } else {
            nk_layout_row_dynamic(ctx, 22, 2);
            if (nk_button_label(ctx, "Trayectorias")) app->telem_plot_mode = 1;
            if (nk_button_label(ctx, "[Basura log10]")) app->telem_plot_mode = 0;

            /* Grafica logaritmica en vivo de basura numerica acumulada */
            float plot_h = (float)telem_h - 142.0f;
            if (plot_h < 80.0f) plot_h = 80.0f;
            draw_ring_plot(ctx, plot_h,
                           tm->hist_log_err_E, tm->hist_count, tm->hist_head, TELEM_HIST_CAP,
                           nk_rgb(52, 211, 153),
                           tm->hist_log_err_traj, nk_rgb(56, 189, 248),
                           -14.0f, 2.0f,
                           1, -6.0f, nk_rgb(239, 68, 68),
                           "log10 Basura Acumulada: Verde=|dE/E0|%% | Azul=|dTheta|(deg) | Roja=1e-6%%");
        }
    }
    nk_end(ctx);

    /* ------------------------------------------------------------------------
     * 3. Panel Inferior Derecho: Subapartado de Validacion Fisica (3 Pestanas)
     * ------------------------------------------------------------------------ */
    if (nk_begin(ctx, "Subapartado de Validacion Fisica en Tiempo Real",
                 nk_rect((float)right_x, (float)val_y, (float)right_w, (float)val_h), scroll_flags)) {

        /* Barra de pestanas */
        nk_layout_row_dynamic(ctx, 26, 3);
        if (nk_button_label(ctx, app->active_val_tab == 0 ? "[1. Conservacion E(t)]" : "1. Conservacion E(t)"))
            app->active_val_tab = 0;
        if (nk_button_label(ctx, app->active_val_tab == 1 ? "[2. Casos Limite]" : "2. Casos Limite"))
            app->active_val_tab = 1;
        if (nk_button_label(ctx, app->active_val_tab == 2 ? "[3. Reversibilidad]" : "3. Reversibilidad"))
            app->active_val_tab = 2;

        /* Barra de veredicto del validador */
        nk_layout_row_begin(ctx, NK_STATIC, 22, 2);
        nk_layout_row_push(ctx, 110);
        char badge[48];
        snprintf(badge, sizeof(badge), "ESTADO: %s", validator_status_label(app->validator.status));
        nk_label_colored(ctx, badge, NK_TEXT_LEFT, val_status_color(app->validator.status));
        nk_layout_row_push(ctx, (float)(right_w - 145));
        nk_label(ctx, app->validator.summary, NK_TEXT_LEFT);
        nk_layout_row_end(ctx);

        const Telemetry *tm = &app->telem;
        ValidatorState  *vs = &app->validator;

        /* ==================== TAB 1: CONSERVACION DE ENERGIA ==================== */
        if (app->active_val_tab == 0) {
            nk_layout_row_dynamic(ctx, 26, 4);
            if (nk_button_label(ctx, "Iniciar V1 (Actual)")) {
                launch_validation(app, VMODE_ENERGY, 0);
            }
            if (nk_button_label(ctx, "Probar Euler (Falla)")) {
                app->integ = INTEG_EULER;
                app->dt = 0.002;
                launch_validation(app, VMODE_ENERGY, 0);
            }
            if (nk_button_label(ctx, "Probar RK4 (dt=0.001)")) {
                app->integ = INTEG_RK4;
                app->dt = 0.001;
                launch_validation(app, VMODE_ENERGY, 0);
            }
            if (nk_button_label(ctx, "Probar GL-IRK4")) {
                app->integ = INTEG_GL_IRK4;
                app->dt = 0.002;
                launch_validation(app, VMODE_ENERGY, 0);
            }

            /* Grafica E(t) y T(t) */
            float emin = 0.0f;
            float emax = (float)(tm->E0 * 1.25 + 1.0);
            draw_ring_plot(ctx, 110.0f,
                           tm->hist_E, tm->hist_count, tm->hist_head, TELEM_HIST_CAP,
                           nk_rgb(251, 191, 36),
                           tm->hist_T, nk_rgb(56, 189, 248),
                           emin, emax,
                           1, (float)tm->E0, nk_rgb(34, 197, 94),
                           "Energia Mecanica E(t) [Amarillo] vs Cinetica T(t) [Azul] | Linea Verde = E0");

            draw_ring_plot(ctx, 110.0f,
                           tm->hist_log_err_E, tm->hist_count, tm->hist_head, TELEM_HIST_CAP,
                           nk_rgb(52, 211, 153),
                           NULL, nk_rgb(0, 0, 0),
                           -14.0f, 2.0f,
                           1, -6.0f, nk_rgb(239, 68, 68),
                           "Filtro V1: log10(|E(t)-E0|/E0 %%) | Debe permanecer bajo linea roja (-6 = 10^-6%%)");
        }
        /* ==================== TAB 2: CASOS LIMITE ==================== */
        else if (app->active_val_tab == 1) {
            nk_layout_row_dynamic(ctx, 26, 4);
            if (nk_button_label(ctx, "2a: <5 deg + FFT")) {
                app->integ = INTEG_GL_IRK4;
                app->dt = 0.002;
                app->speed_mult = 5;
                launch_validation(app, VMODE_LIMIT_FFT, 0);
            }
            if (nk_button_label(ctx, "2b: m2 -> 0")) {
                app->integ = INTEG_GL_IRK4;
                app->dt = 0.002;
                app->speed_mult = 2;
                launch_validation(app, VMODE_LIMIT_M2_ZERO, 0);
            }
            if (nk_button_label(ctx, "2c: Bloqueo L2=0")) {
                app->integ = INTEG_GL_IRK4;
                app->dt = 0.002;
                app->speed_mult = 2;
                launch_validation(app, VMODE_LIMIT_LOCKED, 0);
            }
            if (nk_button_label(ctx, "2c-alt: L2=0.01")) {
                app->integ = INTEG_RK4;
                app->dt = 0.002;
                app->speed_mult = 2;
                launch_validation(app, VMODE_LIMIT_LOCKED, 1);
            }

            if (vs->mode == VMODE_LIMIT_FFT) {
                char row[160];
                nk_layout_row_dynamic(ctx, 20, 2);
                snprintf(row, sizeof(row), "Modo 1 (f-): Teor = %.4f Hz | FFT = %.4f Hz (err %.2f%%)",
                         vs->f_minus_teor, vs->f_peak1_sim, vs->fft_err1_pct);
                nk_label(ctx, row, NK_TEXT_LEFT);

                snprintf(row, sizeof(row), "Modo 2 (f+): Teor = %.4f Hz | FFT = %.4f Hz (err %.2f%%)",
                         vs->f_plus_teor, vs->f_peak2_sim, vs->fft_err2_pct);
                nk_label(ctx, row, NK_TEXT_LEFT);

                draw_fft_plot(ctx, 195.0f, vs);
            } else if (vs->mode == VMODE_LIMIT_M2_ZERO || vs->mode == VMODE_LIMIT_LOCKED) {
                char row[160];
                nk_layout_row_dynamic(ctx, 22, 1);
                snprintf(row, sizeof(row), "Periodo Ideal T = 2*pi*sqrt(L/g) : %.6f s", vs->period_ideal);
                nk_label(ctx, row, NK_TEXT_LEFT);

                snprintf(row, sizeof(row), "Periodo Exacto (AGM amplitud)    : %.6f s", vs->period_exact_agm);
                nk_label(ctx, row, NK_TEXT_LEFT);

                snprintf(row, sizeof(row), "Periodo Simulado (cruces por 0)  : %.6f s  (ciclos=%d)",
                         vs->period_sim, vs->cross_count > 0 ? vs->cross_count - 1 : 0);
                nk_label_colored(ctx, row, NK_TEXT_LEFT, nk_rgb(56, 189, 248));

                snprintf(row, sizeof(row), "Error vs Ideal: %.4f%%   |   Error vs Exacto AGM: %.5f%%",
                         vs->period_err_ideal_pct, vs->period_err_exact_pct);
                nk_label_colored(ctx, row, NK_TEXT_LEFT,
                                 (vs->period_err_ideal_pct < 0.2) ? nk_rgb(34, 197, 94) : nk_rgb(251, 191, 36));

                nk_layout_row_dynamic(ctx, 20, 1);
                nk_label(ctx, "Nota: m2=0 usa ecuaciones regularizadas (sin NaN); L2=0.01 usa sub-stepping automatico.",
                         NK_TEXT_LEFT);
            } else {
                nk_layout_row_dynamic(ctx, 24, 1);
                nk_label(ctx, "Pulsa 2a, 2b o 2c arriba para ejecutar la reduccion exacta en tiempo real.",
                         NK_TEXT_LEFT);
            }
        }
        /* ==================== TAB 3: REVERSIBILIDAD TEMPORAL ==================== */
        else {
            nk_layout_row_dynamic(ctx, 26, 4);
            app->ui_rev_T = nk_propertyf(ctx, "T ida (s)", 1.0f, app->ui_rev_T, 15.0f, 1.0f, 0.2f);
            if (nk_button_label(ctx, "Ejecutar V3 (Actual)")) {
                app->speed_mult = 2;
                launch_validation(app, VMODE_REVERSIBILITY, 0);
            }
            if (nk_button_label(ctx, "V3 con GL-IRK4")) {
                app->integ = INTEG_GL_IRK4;
                app->dt = 0.002;
                app->speed_mult = 2;
                launch_validation(app, VMODE_REVERSIBILITY, 0);
            }
            if (nk_button_label(ctx, "V3 con Euler")) {
                app->integ = INTEG_EULER;
                app->dt = 0.002;
                app->speed_mult = 2;
                launch_validation(app, VMODE_REVERSIBILITY, 0);
            }

            if (vs->mode == VMODE_REVERSIBILITY) {
                nk_size prog = 0;
                nk_size total = (nk_size)(2 * vs->rev_N_steps);
                if (vs->rev_phase == REV_PHASE_FORWARD) prog = (nk_size)vs->rev_step_cur;
                else if (vs->rev_phase == REV_PHASE_BACKWARD) prog = (nk_size)(vs->rev_N_steps + vs->rev_step_cur);
                else if (vs->rev_phase == REV_PHASE_DONE) prog = total;

                nk_layout_row_dynamic(ctx, 20, 1);
                nk_progress(ctx, &prog, total > 0 ? total : 1, NK_FIXED);

                char row[160];
                nk_layout_row_dynamic(ctx, 22, 1);
                const char *ph = (vs->rev_phase == REV_PHASE_FORWARD)  ? "FASE 1: IDA (traza azul)" :
                                 (vs->rev_phase == REV_PHASE_BACKWARD) ? "FASE 2: VUELTA tras invertir omega (traza verde)" :
                                 (vs->rev_phase == REV_PHASE_DONE)     ? "PRUEBA COMPLETADA (compara trazas azul vs verde)" :
                                                                         "LISTA";
                nk_label_colored(ctx, ph, NK_TEXT_LEFT, nk_rgb(56, 189, 248));

                if (vs->rev_phase == REV_PHASE_DONE) {
                    snprintf(row, sizeof(row), "Error de retorno angular  ||dTheta||_2 = %.3e rad (%.3e deg)",
                             vs->rev_err_theta, vs->rev_err_theta * 180.0 / M_PI);
                    nk_label_colored(ctx, row, NK_TEXT_LEFT,
                                     (vs->rev_err_theta < 1e-4) ? nk_rgb(34, 197, 94) : nk_rgb(239, 68, 68));

                    snprintf(row, sizeof(row), "Error de retorno velocidad ||dOmega||_2 = %.3e rad/s",
                             vs->rev_err_omega);
                    nk_label(ctx, row, NK_TEXT_LEFT);

                    snprintf(row, sizeof(row), "Error total de estado      ||dY||_2     = %.3e  (pasos exactos: %ld + %ld)",
                             vs->rev_err_total, vs->rev_N_steps, vs->rev_N_steps);
                    nk_label(ctx, row, NK_TEXT_LEFT);
                } else {
                    snprintf(row, sizeof(row), "Pasos exactos programados: %ld ida + %ld vuelta (dt = %.4f s)",
                             vs->rev_N_steps, vs->rev_N_steps, app->dt);
                    nk_label(ctx, row, NK_TEXT_LEFT);
                }
            } else {
                nk_layout_row_dynamic(ctx, 24, 1);
                nk_label(ctx, "Corre T s sin friccion, invierte (omega1, omega2) -> (-omega1, -omega2) y regresa T s.",
                         NK_TEXT_LEFT);
                nk_label(ctx, "En el canvas veras la traza de IDA (azul) y la de VUELTA (verde) superpuestas.",
                         NK_TEXT_LEFT);
            }
        }
    }
    nk_end(ctx);
}
