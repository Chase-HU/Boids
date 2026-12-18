#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
#include "vec2.hpp"

constexpr int INITIAL_WINDOW_W = 960;
constexpr int INITIAL_WINDOW_H = 720;

constexpr int NUM_BOIDS = 200;
constexpr float MAX_SPEED = 160.0f;        // 像素/秒
constexpr float MIN_SPEED = 80.0f;
constexpr float MAX_FORCE = 240.0f;        // 每条规则的转向力上限，像素/秒²
constexpr float PERCEPTION_RADIUS = 70.0f; // 邻居感知半径
constexpr float SEPARATION_RADIUS = 24.0f; // 小于这个距离才触发分离

// 三条规则的权重
constexpr float W_SEPARATION = 1.5f;
constexpr float W_ALIGNMENT = 1.0f;
constexpr float W_COHESION = 1.0f;
constexpr float W_MOUSE = 2.0f;

const char* FONT_PATH = "/usr/share/fonts/truetype/ubuntu/UbuntuMono-R.ttf";

struct Boid {
    Vec2 pos;
    Vec2 vel;
};

// 环面最短位移：from -> to 的向量；跨边界时走“对面”那条更近的路
Vec2 wrapDelta(Vec2 from, Vec2 to, float W, float H) {
    Vec2 d = to - from;
    if (d.x > W * 0.5f) d.x -= W;
    if (d.x < -W * 0.5f) d.x += W;
    if (d.y > H * 0.5f) d.y -= H;
    if (d.y < -H * 0.5f) d.y += H;
    return d;
}

Vec2 limit(Vec2 v, float maxLen) {
    float len = v.length();
    if (len > maxLen && len > 0.0f) return v * (maxLen / len);
    return v;
}

// 转向力：想去 desiredVel，返回 (desiredVel - vel) 并限幅
Vec2 steerTowards(Vec2 desiredVel, Vec2 vel) {
    return limit(desiredVel - vel, MAX_FORCE);
}

// 标准 Boids（Reynolds 1987）：三条规则都只看感知半径内的局部邻居
void updateBoids(std::vector<Boid>& birds, float dt, float W, float H, Vec2 mousePos, bool mouseAttract, bool mouseRepel) {
    for (size_t i = 0; i < birds.size(); ++i) {
        Boid& b = birds[i];

        Vec2 sepSum{0.0f, 0.0f};  // 分离：远离过近邻居的方向和
        int sepCount = 0;
        Vec2 aliSum{0.0f, 0.0f};  // 对齐：邻居速度之和
        Vec2 cohSum{0.0f, 0.0f};  // 聚合：邻居位置偏移之和
        int neighborCount = 0;

        for (size_t j = 0; j < birds.size(); ++j) {
            if (i == j) continue;
            Vec2 d = wrapDelta(b.pos, birds[j].pos, W, H);
            float distSq = d.lengthSq();
            if (distSq > PERCEPTION_RADIUS * PERCEPTION_RADIUS) continue;

            neighborCount++;

            // the mass center of vel
            aliSum += birds[j].vel;

            // the mass center of position 
            cohSum += d;

            if (distSq < SEPARATION_RADIUS * SEPARATION_RADIUS && distSq > 1e-6f) {
                sepSum -= d * (1.0f / distSq);  // 越近排斥越强
                sepCount++;
            }
        }

        Vec2 accel{0.0f, 0.0f};

        // 规则 1：分离 —— 远离过近的邻居
        if (sepCount > 0 && sepSum.lengthSq() > 0.0f) {
            Vec2 desired = sepSum.normalized() * MAX_SPEED;
            accel += steerTowards(desired, b.vel) * W_SEPARATION;
        }

        if (neighborCount > 0) {
            // 规则 2：对齐 —— 朝邻居的平均速度方向飞
            Vec2 avgVel = aliSum * (1.0f / static_cast<float>(neighborCount));
            if (avgVel.lengthSq() > 0.0f) {
                accel += steerTowards(avgVel.normalized() * MAX_SPEED, b.vel) * W_ALIGNMENT;
            }

            // 规则 3：聚合 —— 朝邻居的平均位置飞
            Vec2 avgOffset = cohSum * (1.0f / static_cast<float>(neighborCount));
            if (avgOffset.lengthSq() > 0.0f) {
                accel += steerTowards(avgOffset.normalized() * MAX_SPEED, b.vel) * W_COHESION;
            }
        }
        // MOUSE INTERACTION 
        if (mouseAttract || mouseRepel) {
            Vec2 toMouse = wrapDelta(b.pos, mousePos, W, H);
            if (toMouse.lengthSq() > 1.0f) {
                float sign = mouseAttract ? 1.0f : -1.0f;
                Vec2 desired = toMouse.normalized() * (MAX_SPEED * sign);
                accel += steerTowards(desired, b.vel) * W_MOUSE;
            }
        }
        b.vel += accel * dt;

        // 限速：不能太快，也不能太慢
        float speed = b.vel.length();
        if (speed > MAX_SPEED) b.vel = b.vel * (MAX_SPEED / speed);
        else if (speed < MIN_SPEED && speed > 0.0f) b.vel = b.vel * (MIN_SPEED / speed);

        b.pos += b.vel * dt;

        // 边界环绕
        if (b.pos.x < 0.0f) b.pos.x += W;
        if (b.pos.x >= W) b.pos.x -= W;
        if (b.pos.y < 0.0f) b.pos.y += H;
        if (b.pos.y >= H) b.pos.y -= H;
    }
}

void drawBoid(SDL_Renderer* renderer, const Boid& b, SDL_Color color) {
    Vec2 dir = b.vel.normalized();
    Vec2 side{-dir.y, dir.x};
    const float size = 12.0f;
    Vec2 nose  = b.pos + dir * size;
    Vec2 tailL = b.pos - dir * (size * 0.6f) + side * (size * 0.5f);
    Vec2 tailR = b.pos - dir * (size * 0.6f) - side * (size * 0.5f);

    SDL_Vertex verts[3] = {
        {{nose.x,  nose.y},  color, {0, 0}},
        {{tailL.x, tailL.y}, color, {0, 0}},
        {{tailR.x, tailR.y}, color, {0, 0}},
    };
    SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
}

void initBirds(std::vector<Boid>& birds, float W, float H, std::mt19937& rng) {
    std::uniform_real_distribution<float> randX(0.0f, W);
    std::uniform_real_distribution<float> randY(0.0f, H);
    std::uniform_real_distribution<float> randAngle(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> randSpeed(80.0f, 160.0f);

    birds.resize(NUM_BOIDS);
    for (Boid& b : birds) {
        b.pos = {randX(rng), randY(rng)};
        float a = randAngle(rng);
        b.vel = {std::cos(a) * randSpeed(rng), std::sin(a) * randSpeed(rng)};

    }
}

void drawText(SDL_Renderer* renderer, TTF_Font* font, const char* text, float x, float y, SDL_Color color) {
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text, color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_Rect dst{static_cast<int>(x), static_cast<int>(y), surf->w, surf->h};
    SDL_FreeSurface(surf);
    if (!tex) return;
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init 失败: %s\n", SDL_GetError());
        return 1;
    }
    
    if (TTF_Init() != 0) {
        std::fprintf(stderr, "TTF_Init 失败: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }


    SDL_Window* window = SDL_CreateWindow(
        "Boids Standard",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        INITIAL_WINDOW_W, INITIAL_WINDOW_H,
        SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::fprintf(stderr, "CreateWindow 失败: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        std::fprintf(stderr, "CreateRenderer 失败: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    TTF_Font* font = TTF_OpenFont(FONT_PATH, 26);
    if (!font) {
        std::fprintf(stderr, "TTF_OpenFont 失败: %s\n",TTF_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    std::mt19937 rng(20261217);
   
    std::vector<Boid> birds;
    initBirds(birds, INITIAL_WINDOW_W, INITIAL_WINDOW_H, rng);
   

    Uint64 prevCounter = SDL_GetPerformanceCounter();
    const double counterFreq = static_cast<double>(SDL_GetPerformanceFrequency());

    bool paused = false;
    float fps = 0.0f;
    double fpsTimer = 0.0;
    int fpsFrames = 0;

   


    bool running = true;
    while (running) {
        SDL_Event event;
        int winW = 0, winH = 0;
        SDL_GetRendererOutputSize(renderer, &winW, &winH);
        const float W = static_cast<float>(winW);
        const float H = static_cast<float>(winH);

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            // 键盘按下
            if (event.type == SDL_KEYDOWN) {
                SDL_Keycode key = event.key.keysym.sym;
                if (key == SDLK_ESCAPE) running = false;
                if (key == SDLK_SPACE) paused = !paused;
                if (key == SDLK_r) {
                    rng.seed(20261217);
                    initBirds(birds, winW, winH, rng);
                }
            }
                
        }

        Uint64 now = SDL_GetPerformanceCounter();
        float rawDt = static_cast<float>((now - prevCounter) / counterFreq);
        prevCounter = now;
        float dt = rawDt;
        if (dt > 0.05f) dt = 0.05f;

        // 每 0.5秒 统计一次帧率
        fpsTimer += rawDt;
        fpsFrames ++;
        if (fpsTimer >= 0.5) {
            fps = static_cast<float>(fpsFrames / fpsTimer);
            fpsTimer = 0.0;
            fpsFrames = 0;
        }

        


        // MOSUE INTERACTION
        int mx = 0, my = 0;
        Uint32 buttons = SDL_GetMouseState(&mx, &my);
        bool mouseAttract = (buttons & SDL_BUTTON_LMASK) != 0;
        bool mouseRepel = (buttons & SDL_BUTTON_RMASK) != 0;
        Vec2 mousePos{static_cast<float>(mx), static_cast<float>(my)};


        if (!paused && W > 0.0f && H > 0.0f) {
            updateBoids(birds, dt, W, H, mousePos, mouseAttract, mouseRepel);
        }

        // background
        SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255);
        SDL_RenderClear(renderer);

        // birds 
        SDL_Color birdColor{30, 230, 60, 255};
        for (const Boid& b : birds) drawBoid(renderer, b, birdColor);

        /*
        // HUD: 半透明底板 + fps + 操作显示
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 20, 20, 20, 180);
        SDL_Rect hudPanel{0, 0, 470, 58};
        SDL_RenderFillRect(renderer, &hudPanel);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        */

        SDL_Color hudColor{235,235,235,255};
        char buf[128];
        if (fps > 0.0f) {
            std::snprintf(buf, sizeof(buf), "FPS %.0f%s", fps, paused ? "[Paused]" : "");
        } else {
            std::snprintf(buf, sizeof(buf), "FPS --%s", paused ? "   [Paused]" : "");
        }
        
        drawText(renderer, font, buf, 10.0f, 8.0f, hudColor);
        
        /*
        drawText(renderer, font, "Left: ATTRACT  RIGTH: REPEAL  SPACE: PAUSE  R: RESET  ESC: EXIT",
                 10.0f, 32.0f, hudColor);
        */
        SDL_RenderPresent(renderer);
    }

    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}