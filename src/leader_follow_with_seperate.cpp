#include <SDL2/SDL.h>
#include <cstdio>
#include "vec2.hpp"
#include <random>
#include <vector>

constexpr int INITIAL_WINDOW_W = 960;
constexpr int INITIAL_WINDOW_H = 720;

constexpr int NUM_FOLLOWERS = 200;
constexpr int NUM_LEADERS = 10;
constexpr float MAX_SPEED = 160.0f;
constexpr float ACCEL_TO_CENTER = 300.0f;
constexpr float ACCEL_NOISE = 150.0f;
constexpr float ACCEL_SEPARATE = 300.0f;
constexpr float SEPARATE_RADIUS = 20.0f;

struct Boid {
    Vec2 pos;
    Vec2 vel;
};



// Here We are gonna abstract the seperate into a force which is acclerate   dv / dt
// for each bird, search an aera first, And then caculate the with_weight center, accl with move againt it 
void sperate_force(std::vector<Boid>& leader_birds, std::vector<Boid>& follower_birds, float dt, float radius) {
    // 用两个指针 把两组鸟合成一个视角， 不copy 用 指针
    std::vector<Boid*> all_birds;
    all_birds.reserve(leader_birds.size() + follower_birds.size());
    for (Boid& b : leader_birds) all_birds.push_back(&b);
    for (Boid& b : follower_birds) all_birds.push_back(&b);

    const float radiusSq = radius * radius;


    for (Boid* bp : all_birds) {
        // for this single bird
        Boid& b = *bp;
        Vec2 away_dir{0.0f, 0.0f};


        for (Boid* op : all_birds) {
            if (op == bp) continue;
            Vec2 to_other = op->pos - b.pos;
            float d2 = to_other.lengthSq();
            if (d2 > radiusSq || d2 < 1e-6f) continue;
            away_dir += to_other * (1.0f / d2);
        }

        if (away_dir.lengthSq() > 0.0f) {
            Vec2 separate_accel = away_dir.normalized() * (-ACCEL_SEPARATE);
            b.vel += separate_accel * dt;
        }
    }

}

void update_follow_leader(std::vector<Boid>& leader_birds, std::vector<Boid>& follower_birds, float dt, float W, float H, std::mt19937& rng) {
    if (leader_birds.empty()) return;

    /*
    // 1.leader 加权质心
    Vec2 center{0.0f, 0.0f};
    for (const Boid& b: birds) center += b.pos;
    center *= (1.0 / static_cast<float>(birds.size()));
    */
    

    std::uniform_real_distribution<float> noise(-1.0f, 1.0f);

    // 2.每只follower： 朝leader加权移动，趋近于跟随最近的leader + 随机扰动
    for (Boid& b : follower_birds) {
        Vec2 to_nearest_leader{0.0f, 0.0f};

        // 求解 leader 加权质心
        for (Boid& leader : leader_birds) {
            // 算出该follower 到 leader 的 向量   vec / r**2 
            Vec2 to_single_leader = leader.pos - b.pos;
            to_single_leader *= (1.0f / to_single_leader.lengthSq());
            to_nearest_leader += to_single_leader;
        }

        
        Vec2 accel = to_nearest_leader.normalized() * ACCEL_TO_CENTER;
        accel += Vec2{noise(rng), noise(rng)} * ACCEL_NOISE;
        b.vel += accel * dt;

        // 限速
        float speed = b.vel.length();
        if (speed > MAX_SPEED) b.vel = b.vel * (MAX_SPEED / speed);

        // 更新位置
        b.pos += b.vel * dt;

        // 边界环绕
        if (b.pos.x < 0.0f) b.pos.x += W;
        if (b.pos.x >= W) b.pos.x -= W;
        if (b.pos.y < 0.0f) b.pos.y += H;
        if (b.pos.y >= H) b.pos.y -= H;
    }

}

void update_leader(std::vector<Boid>& leader_birds, float dt, float W, float H, std::mt19937& rng) {
    for (Boid& b : leader_birds) {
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
    Vec2 nose = b.pos + dir * size;
    Vec2 tailL = b.pos - dir * (size * 0.6f) + side * (size * 0.5f);
    Vec2 tailR = b.pos - dir * (size * 0.6f) - side * (size * 0.5f);

    SDL_Vertex verts[3] = {
        {{nose.x, nose.y}, color, {0,0}},
        {{tailL.x, tailL.y}, color, {0,0}},
        {{tailR.x, tailR.y}, color, {0,0}},
    };
    SDL_RenderGeometry(renderer, nullptr, verts, 3, nullptr, 0);
}

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init 失败: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow(
        "Boids",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        INITIAL_WINDOW_W, INITIAL_WINDOW_H,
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

    // 固定种子
    std::mt19937 rng(20261217);
    std::uniform_real_distribution<float> randX(0.0f, INITIAL_WINDOW_W);
    std::uniform_real_distribution<float> randY(0.0f, INITIAL_WINDOW_H);
    std::uniform_real_distribution<float> randAngle(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> randSpeed(80.0f, 160.0f);


    // Bird s
    std::vector<Boid> follower_birds(NUM_FOLLOWERS);
    std::vector<Boid> leader_birds(NUM_LEADERS);

    // 初始化 follower
    for (Boid& b : follower_birds) {
        b.pos = {randX(rng), randY(rng)};
        float a = randAngle(rng);
        b.vel = {std::cos(a) * randSpeed(rng), std::sin(a) * randSpeed(rng)};
    }

    // 初始化 leader 
    for (Boid& b : leader_birds) {
        b.pos = {randX(rng), randY(rng)};
        float a = randAngle(rng);
        b.vel = {std::cos(a) * randSpeed(rng), std::sin(a) * randSpeed(rng)};
    }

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
        if (W > 0.0f && H > 0.0f) {
            update_leader(leader_birds, dt, W, H, rng);
            sperate_force(leader_birds, follower_birds, dt, SEPARATE_RADIUS);
            update_follow_leader(leader_birds, follower_birds, dt, W, H, rng);
        }

        // 渲染
        SDL_SetRenderDrawColor(renderer, 20, 24, 32, 255);
        SDL_RenderClear(renderer);

        
        // follower_birds 
        SDL_Color follower_birdColor{240, 220, 100, 255};
        for (const Boid& b : follower_birds) {
            drawBoid(renderer, b, follower_birdColor);
            
        }

        // leader_birds 
        SDL_Color leader_birdColor{30, 220, 50, 255};
        for (const Boid& b : leader_birds) {
            drawBoid(renderer, b, leader_birdColor);
        }

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}