#include <math.h>
#include <SDL3/SDL.h>
#include "window.h"
#include "camera.h"
#include "renderer.h"
#include "log.h"

bool window_init(window_t *window, const char *title, int width, int height, bool vsync) {
    *window = (window_t){0};
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        LOG_INFO("SDL initialization failed: %s", SDL_GetError());
        return false;
    }

    if (!SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4) ||
        !SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) ||
        !SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8) ||
        !SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8) ||
        !SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8) ||
        !SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8) ||
        !SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24) ||
        !SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1)) {
        LOG_INFO("OpenGL configuration failed: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }

    window->handle = SDL_CreateWindow(title, width, height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window->handle) {
        LOG_INFO("Window creation failed: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }
    window->context = SDL_GL_CreateContext(window->handle);
    if (!window->context) {
        LOG_INFO("OpenGL context creation failed: %s", SDL_GetError());
        window_destroy(window);
        return false;
    }
    if (!SDL_GL_SetSwapInterval(vsync ? 1 : 0)) {
        LOG_INFO("Failed to set VSync %s: %s", vsync ? "on" : "off", SDL_GetError());
        if (!vsync) {
            window_destroy(window);
            return false;
        }
    }
    return true;
}

static bool input_scale(SDL_Window *window, double *scale_x, double *scale_y, int *pixel_height) {
    int window_width, window_height, pixel_width;
    if (!SDL_GetWindowSize(window, &window_width, &window_height) ||
        !SDL_GetWindowSizeInPixels(window, &pixel_width, pixel_height) ||
        window_width <= 0 || window_height <= 0 || pixel_width <= 0 || *pixel_height <= 0) {
        return false;
    }
    *scale_x = (double)pixel_width / window_width;
    *scale_y = (double)*pixel_height / window_height;
    return true;
}

static bool frame(SDL_Window *window, scene_t *scene, const camera_t *camera, const SDL_FPoint *cursor,
                  double fps, unsigned *frame_count) {
    if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) return true;

    int width, height;
    if (!SDL_GetWindowSizeInPixels(window, &width, &height)) return false;
    if (width <= 0 || height <= 0) return true;

    double sx, sy, world_x, world_y;
    int pixel_height;
    if (!input_scale(window, &sx, &sy, &pixel_height)) return false;
    camera_screen_to_world(camera, cursor->x * sx, pixel_height - cursor->y * sy,
                           &world_x, &world_y);
    if (!renderer_frame(scene, camera, width, height, world_x / 1000.0, world_y / 1000.0, fps)) {
        return false;
    }
    if (!SDL_GL_SwapWindow(window)) return false;
    ++*frame_count;
    return true;
}

static void log_camera_state(const char *action, const camera_t *camera) {
    LOG_INFO("%s: zoom=%.17g px/um, camera=(%.17g, %.17g) um",
             action, camera->zoom, camera->x, camera->y);
}

static bool handle_event(SDL_Window *window, camera_t *camera, SDL_FPoint *cursor,
                         const SDL_Event *event, bool *redraw, bool *pan_moved, bool *zoom_changed) {
    switch (event->type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            return false;

        case SDL_EVENT_WINDOW_SHOWN:
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESTORED:
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
            *redraw = true;
            break;

        case SDL_EVENT_WINDOW_FOCUS_LOST:
            *pan_moved = false;
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event->button.button == SDL_BUTTON_MIDDLE) *pan_moved = false;
            break;

        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event->button.button == SDL_BUTTON_MIDDLE && *pan_moved) {
                log_camera_state("Camera pan completed", camera);
                *pan_moved = false;
            }
            break;

        case SDL_EVENT_MOUSE_MOTION: {
            *cursor = (SDL_FPoint){ event->motion.x, event->motion.y };
            *redraw = true;
            if (!(event->motion.state & SDL_BUTTON_MMASK)) break;
            double sx, sy;
            int height;
            if (input_scale(window, &sx, &sy, &height)) {
                const double previous_x = camera->x;
                const double previous_y = camera->y;
                camera_pan(camera, event->motion.xrel * sx, -event->motion.yrel * sy);
                if (camera->x != previous_x || camera->y != previous_y) *pan_moved = true;
            }
            break;
        }

        case SDL_EVENT_MOUSE_WHEEL: {
            *cursor = (SDL_FPoint){ event->wheel.mouse_x, event->wheel.mouse_y };
            *redraw = true;
            double steps = event->wheel.y;
            if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) steps = -steps;
            if (steps == 0.0) break;
            double sx, sy;
            int height;
            if (input_scale(window, &sx, &sy, &height)) {
                const double previous_zoom = camera->zoom;
                camera_zoom_at(camera, event->wheel.mouse_x * sx,
                               height - event->wheel.mouse_y * sy, steps);
                if (camera->zoom != previous_zoom) *zoom_changed = true;
            }
            break;
        }
    }
    return true;
}

int window_run(window_t *window, scene_t *scene) {
    int width = 0, height = 0;
    SDL_GetWindowSizeInPixels(window->handle, &width, &height);
    LOG_INFO("SISKIN STARTED (%d x %d px)", width, height);

    camera_t camera = { .zoom = 1.0 };
    log_camera_state("Camera initial", &camera);
    SDL_FPoint cursor = {0};
    SDL_GetMouseState(&cursor.x, &cursor.y);
    Uint64 fps_start = SDL_GetTicksNS();
    unsigned frame_count = 0;
    double fps = 0.0;
    bool running = true;
    bool redraw = true;
    bool pan_moved = false;
    int result = 0;

    while (running) {
        Uint64 elapsed = SDL_GetTicksNS() - fps_start;
        if (elapsed >= SDL_NS_PER_SECOND) {
            fps = (double)frame_count * SDL_NS_PER_SECOND / elapsed;
            fps_start += elapsed;
            frame_count = 0;
            redraw = true;
        }
        if (redraw) {
            if (!frame(window->handle, scene, &camera, &cursor, fps, &frame_count)) {
                LOG_INFO("Rendering failed: %s", SDL_GetError());
                result = 1;
                break;
            }
            redraw = false;
        }

        SDL_Event event;
        elapsed = SDL_GetTicksNS() - fps_start;
        int timeout_ms = elapsed >= SDL_NS_PER_SECOND ? 0 :
            (int)((SDL_NS_PER_SECOND - elapsed + SDL_NS_PER_MS - 1) / SDL_NS_PER_MS);
        SDL_ClearError();
        if (!SDL_WaitEventTimeout(&event, timeout_ms)) {
            if (*SDL_GetError()) {
                LOG_INFO("Event processing failed: %s", SDL_GetError());
                result = 1;
                break;
            }
            continue;
        }
        bool zoom_changed = false;
        do {
            running = handle_event(window->handle, &camera, &cursor, &event, &redraw,
                                   &pan_moved, &zoom_changed);
        } while (running && SDL_PollEvent(&event));
        if (zoom_changed) log_camera_state("Camera zoom", &camera);
    }
    LOG_INFO("SISKIN STOPPED");
    return result;
}

int window_run_benchmark(window_t *window, scene_t *scene, const benchmark_t *benchmark) {
    int interval, width, height;
    if (!SDL_GL_GetSwapInterval(&interval) || interval != 0) {
        LOG_INFO("Benchmark requires VSync off");
        return 1;
    }
    if (!SDL_GetWindowSizeInPixels(window->handle, &width, &height) || width <= 0 || height <= 0) {
        LOG_INFO("Failed to get benchmark viewport: %s", SDL_GetError());
        return 1;
    }

    LOG_INFO("Benchmark start: %d objects, viewport %d x %d px, VSync off",
             benchmark->object_count, width, height);
    LOG_INFO("Lines: %d, fill strokes: %d, arcs: %d, shapes: %d, vias: %d",
             scene->lines.count, scene->fill_lines.count, scene->arcs.count,
             scene->shapes.count, scene->vias.count);

    const double zoom = fmin(width / (1.1 * benchmark->width_um), height / (1.1 * benchmark->height_um));
    const camera_t base_camera = { .x = -width / (2.0 * zoom), .y = -height / (2.0 * zoom), .zoom = zoom };
    const Uint64 warmup_ns = SDL_NS_PER_SECOND;
    const Uint64 duration_ns = 5 * SDL_NS_PER_SECOND;
    const Uint64 start = SDL_GetTicksNS();
    Uint64 measurement_start = 0, sample_start = 0;
    unsigned sample_frames = 0, total_frames = 0;
    double fps = 0.0;
    bool running = true;
    bool completed = false;
    int result = 0;
    SDL_FPoint cursor = {0};
    SDL_GetMouseState(&cursor.x, &cursor.y);

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                event.type == SDL_EVENT_WINDOW_MINIMIZED) {
                running = false;
            }
        }
        if (!running) break;

        Uint64 now = SDL_GetTicksNS();
        if (!measurement_start && now - start >= warmup_ns) {
            measurement_start = sample_start = now;
            sample_frames = 0;
            LOG_INFO("Benchmark warmup completed; measuring for 5 seconds");
        }
        if (measurement_start && now - measurement_start >= duration_ns) {
            completed = true;
            break;
        }

        const double seconds = (double)(now - start) / SDL_NS_PER_SECOND;
        camera_t camera = base_camera;
        camera_pan(&camera, sin(seconds * 1.5) * width * 0.1,
                            sin(seconds * 2.0) * height * 0.1);

        const unsigned before = sample_frames;
        if (!frame(window->handle, scene, &camera, &cursor, fps, &sample_frames)) {
            LOG_INFO("Benchmark rendering failed: %s", SDL_GetError());
            result = 1;
            break;
        }

        if (measurement_start) {
            total_frames += sample_frames - before;
            now = SDL_GetTicksNS();
            const Uint64 elapsed = now - sample_start;
            if (elapsed >= SDL_NS_PER_SECOND) {
                fps = (double)sample_frames * SDL_NS_PER_SECOND / elapsed;
                LOG_INFO("Benchmark FPS: %.1f (%u frames in %.3f s)",
                         fps, sample_frames, (double)elapsed / SDL_NS_PER_SECOND);
                sample_start = now;
                sample_frames = 0;
            }
        }
    }

    if (measurement_start) {
        const Uint64 end = SDL_GetTicksNS();
        const double seconds = (double)(end - measurement_start) / SDL_NS_PER_SECOND;
        if (sample_frames > 0 && end > sample_start) {
            const double sample_seconds = (double)(end - sample_start) / SDL_NS_PER_SECOND;
            LOG_INFO("Benchmark FPS: %.1f (%u frames in %.3f s)",
                     sample_frames / sample_seconds, sample_frames, sample_seconds);
        }
        LOG_INFO("Benchmark %s: %d objects, %u frames in %.3f s, average FPS %.1f",
                 completed ? "result" : "interrupted", benchmark->object_count,
                 total_frames, seconds, seconds > 0.0 ? total_frames / seconds : 0.0);
    } else {
        LOG_INFO("Benchmark interrupted during warmup");
    }
    return result;
}

void window_destroy(window_t *window) {
    if (window->context) SDL_GL_DestroyContext(window->context);
    if (window->handle) SDL_DestroyWindow(window->handle);
    SDL_Quit();
    *window = (window_t){0};
}
