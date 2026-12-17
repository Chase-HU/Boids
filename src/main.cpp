#include <SDL2/SDL.h>
#include <cstdio>
#include "vec2.hpp"

constexpr int WINDOW_W = 960;
constexpr int WINDOW_H = 720;

struct Boid {
    Vec2 pos;
    Vec2 vel;
};


int main(int argc, char** argv) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init 失败: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow(
        "Boids",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        WINDOW_W, WINDOW_H,
        SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::fprintf(stderr, "CreateWindow 失败: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }

    if (!renderer) {
        std::fprintf(stderr, "CreateRenderer 失败: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Bird 
    Boid bird;
    bird.pos = {WINDOW_W * 0.5f, WINDOW_H * 0.5f};
    bird.vel = {220.0f, 80.0f}; // pixaly per sec

    Uint64 prevCounter = SDL_GetPerformanceCounter();  // tick 
    const double counterFrep = static_cast<double>(SDL_GetPerformanceFrequency());  // tick / s

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                running = false;
            }
        }

        // 帧间隔 dt(s)
        Uint64 now = SDL_GetPerformanceCounter();  // tick 
        float dt = static_cast<float>((now - prevCounter) / counterFrep);
        prevCounter = now;
        if (dt > 0.05f) dt = 0.05f;  // 拖窗口/暂停后防止一帧跳太远

        // 每帧读取实际绘制区域尺寸
        int winW = 0, winH = 0;
        SDL_GetRendererOutputSize(renderer, &winW, &winH);
        const float W = static_cast<float>(winW);
        const float H = static_cast<float>(winH);

        // update 
        bird.pos += bird.vel * dt;

        // 边界环绕
        if (W > 0.0f && H > 0.0f) {  // 窗口最小化时尺寸可能是 0
            if (bird.pos.x < 0.0f) bird.pos.x += W;
            if (bird.pos.x >= W) bird.pos.x -= W;
            if (bird.pos.y < 0.0f) bird.pos.y += H;
            if (bird.pos.y >= H) bird.pos.y -= H;
        }

        // 渲染
        SDL_SetRenderDrawColor(renderer, 20, 24, 32, 255);
        SDL_RenderClear(renderer);

        // 三角形表示鸟
        Vec2 dir = bird.vel.normalized();
        Vec2 side{-dir.y, dir.x}; // 与 dir 垂直
        const float size = 12.0f;
        Vec2 nose = bird.pos + dir * size;
        Vec2 tailL = bird.pos - dir * (size * 0.6f) + side * (size * 0.5f);
        Vec2 tailR = bird.pos - dir * (size * 0.6f) - side * (size * 0.5f);
        SDL_Color color{240, 220, 100, 255};
        SDL_Vertex verts[3] = {
            {{nose.x, nose.y}, color, {0,0}},
            {{tailL.x, tailL.y}, color, {0,0}},
            {{tailR.x, tailR.y}, color, {0,0}},
        };

        SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}