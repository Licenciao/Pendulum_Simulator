#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_SDL_RENDERER_SDL_H <SDL2/SDL.h>

#include "nuklear.h"
#include "nuklear_sdl_renderer.h"
#include "ui_sdl.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    int smoke_frames = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--smoke-test") == 0) {
            smoke_frames = 30;
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "Error iniciando SDL2: %s\n", SDL_GetError());
        return 1;
    }

    int win_w = 1400;
    int win_h = 840;

    Uint32 win_flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (smoke_frames > 0) {
        win_flags = SDL_WINDOW_HIDDEN;
    }

    SDL_Window *win = SDL_CreateWindow(
        "Pendulo Doble Lab — Telemetria de Basura Numerica y Validacion Fisica",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        win_w, win_h, win_flags
    );
    if (!win) {
        fprintf(stderr, "Error creando ventana SDL2: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(
        win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!renderer) {
        renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        fprintf(stderr, "Error creando renderer SDL2: %s\n", SDL_GetError());
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    struct nk_context *ctx = nk_sdl_init(win, renderer);
    {
        struct nk_font_atlas *atlas;
        nk_sdl_font_stash_begin(&atlas);
        nk_sdl_font_stash_end();
    }
    ui_apply_theme(ctx);

    AppState app;
    app_state_init(&app);

    int running = 1;
    int frames_done = 0;
    Uint64 last_ticks = SDL_GetTicks64();
    double sim_accum = 0.0;

    while (running) {
        SDL_Event evt;
        nk_input_begin(ctx);
        while (SDL_PollEvent(&evt)) {
            if (evt.type == SDL_QUIT) {
                running = 0;
            } else if (evt.type == SDL_KEYDOWN) {
                if (evt.key.keysym.sym == SDLK_ESCAPE) {
                    running = 0;
                } else if (evt.key.keysym.sym == SDLK_SPACE) {
                    app.paused = !app.paused;
                } else if (evt.key.keysym.sym == SDLK_r) {
                    app.validator.mode   = VMODE_NONE;
                    app.validator.status = VAL_IDLE;
                    app_state_reset(&app);
                }
            }
            nk_sdl_handle_event(&evt);
        }
        nk_sdl_handle_grab();
        nk_input_end(ctx);

        /* Avance fisico en tiempo real (desacoplado del frame rate) */
        Uint64 now_ticks = SDL_GetTicks64();
        double frame_dt = (double)(now_ticks - last_ticks) / 1000.0;
        last_ticks = now_ticks;
        if (frame_dt > 0.05) frame_dt = 0.05;
        if (smoke_frames > 0) frame_dt = 0.016;

        int steps_to_run = 0;
        if (!app.paused) {
            sim_accum += frame_dt * (double)app.speed_mult;
            steps_to_run = (int)(sim_accum / app.dt);
            if (steps_to_run > 400) steps_to_run = 400;
            sim_accum -= (double)steps_to_run * app.dt;
        } else if (app.step_once) {
            steps_to_run = 1;
            app.step_once = 0;
        }

        for (int s = 0; s < steps_to_run; s++) {
            StepDiagnostics diag;
            int rc = integrator_step(&app.estado, app.dt, &app.params, app.integ, &diag);
            if (rc != 0) {
                app.paused = 1;
                app.error_safe_banner = 1;
                app.telem.had_nan = 1;
                app.telem.health  = HEALTH_CHAOTIC_LOST;
                break;
            }
            telemetry_update(&app.telem, &app.estado, app.dt, &app.params, app.integ, &diag);

            int keep_going = validator_step_update(&app.validator, &app.estado,
                                                   app.telem.t, app.dt,
                                                   &app.params, &app.telem);
            if (!keep_going) {
                app.paused = 1;
                break;
            }
            if ((app.telem.step_count % 4) == 0) {
                app_state_push_trail(&app);
            }
        }

        /* Construir UI y renderizar */
        SDL_GetWindowSize(win, &win_w, &win_h);
        ui_build_nuklear(ctx, &app, win_w, win_h);

        SDL_SetRenderDrawColor(renderer, 14, 19, 27, 255);
        SDL_RenderClear(renderer);

        SDL_Rect canvas_rect = {0, 0, (int)(win_w * 0.45f), (int)(win_h * 0.56f)};
        ui_render_pendulum_canvas(renderer, &app, canvas_rect);

        nk_sdl_render(NK_ANTI_ALIASING_ON);
        SDL_RenderPresent(renderer);

        if (smoke_frames > 0) {
            frames_done++;
            if (frames_done >= smoke_frames) {
                printf("SMOKE TEST OK: %d frames renderizados, t=%.3f s, E_err=%.3e%%\n",
                       frames_done, app.telem.t, app.telem.energy_err_pct_max);
                running = 0;
            }
        }
    }

    nk_sdl_shutdown();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
