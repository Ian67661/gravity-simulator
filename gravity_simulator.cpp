#include <cstddef>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <vector>
#include <cmath>
#include <deque>
#include <string>
#include <sstream>
#include <iomanip>
#include "rlutil.h"

// 常數設定
const int SCREEN_WIDTH = 80;
const int SCREEN_HEIGHT = 24;
const int NUM_PARTICLES = 30; // 調整粒子數量以平衡效能與視覺
const int TRAIL_LENGTH = 20;   // 軌跡長度
const double MAX_PARTICLE_SPEED = 5.0; // 粒子最大速度

// 簡單的二維點結構
struct Point {
    int x, y;
};

// 粒子結構
struct Particle {
    double x, y; // 精確位置
    double prev_x, prev_y; // 前一時刻的位置，用於Velocity Verlet
    double vx, vy; // 速度
    char display_char; // 主要顯示字元
    std::deque<Point> history; // 歷史位置軌跡
};

// 用於雙緩衝的螢幕單元格結構
struct ScreenCell {
    char character = ' ';
    int color = rlutil::BLACK; // 預設背景色
};

// 前後緩衝區
ScreenCell frontBuffer[SCREEN_WIDTH][SCREEN_HEIGHT];
ScreenCell backBuffer[SCREEN_WIDTH][SCREEN_HEIGHT];

// 重力核心結構
struct GravityWell {
    double x, y;
};

// 計算加速度的輔助函式
std::pair<double, double> calculate_acceleration(double p_x, double p_y, const GravityWell& well, double g_constant, double gravity_multiplier, double gravity_softening) {
    double dx = well.x - p_x;
    double dy = well.y - p_y;
    // 引入柔化參數，防止近距離力過大
    double distSq = dx * dx + dy * dy + gravity_softening * gravity_softening;

    // --- FIX: Add safety check to prevent division by zero ---
    if (distSq < 1e-9) {
        return {0.0, 0.0};
    }

    double ax = 0.0;
    double ay = 0.0;

    double dist = sqrt(distSq);
    double acc_magnitude = (g_constant * gravity_multiplier) / distSq;
    ax = acc_magnitude * dx / dist;
    ay = acc_magnitude * dy / dist;
    
    return {ax, ay};
}

// 程式主迴圈的旗標
bool running = true;
long long frame_count = 0; // Added for pulsing effect

// 主函式
int main() {
    rlutil::hidecursor();
    srand(time(0));

    GravityWell well = {SCREEN_WIDTH / 2.0, SCREEN_HEIGHT / 2.0};

    std::vector<Particle> particles(NUM_PARTICLES);
    const char CHAR_OPTIONS[] = {'*', '.', 'o'};
    
    auto reset_particles = [&]() {
        for (int i = 0; i < NUM_PARTICLES; ++i) {
            particles[i].x = (double)(rand() % SCREEN_WIDTH);
            particles[i].y = (double)(rand() % SCREEN_HEIGHT);
            particles[i].display_char = CHAR_OPTIONS[rand() % 3];

            double dx = particles[i].x - well.x;
            double dy = particles[i].y - well.y;
            double dist = sqrt(dx * dx + dy * dy);
            if (dist < 1) dist = 1;
            const double initial_speed = 0.5;
            particles[i].vx = -dy / dist * initial_speed;
            particles[i].vy = dx / dist * initial_speed;
            
            // 初始化 Velocity Verlet 所需的 prev_x, prev_y
            particles[i].prev_x = particles[i].x - particles[i].vx;
            particles[i].prev_y = particles[i].y - particles[i].vy;
            
            particles[i].history.clear();
            Point start_pos = {(int)particles[i].x, (int)particles[i].y};
            for(int j = 0; j < TRAIL_LENGTH; ++j) {
                particles[i].history.push_back(start_pos);
            }
        }
    };
    
    double g_constant = 0.5;
    double gravity_multiplier = 1.0;
    double gravity_softening = 1.0;
    bool paused = false;
    double time_step_multiplier = 1.0; // 新增：時間步長倍率
    
    reset_particles();

    const std::vector<int> color_gradient = {
        rlutil::WHITE, rlutil::LIGHTRED, rlutil::YELLOW, rlutil::LIGHTCYAN,
        rlutil::LIGHTBLUE, rlutil::BLUE, rlutil::GREY, rlutil::DARKGREY
    };

    rlutil::cls(); // Initial clear
    while (running) {
        frame_count++; // Increment frame count
        // --- 0. 清空後台緩衝區 ---
        for (int y = 0; y < SCREEN_HEIGHT; ++y) {
            for (int x = 0; x < SCREEN_WIDTH; ++x) {
                backBuffer[x][y] = {' ', rlutil::BLACK};
            }
        }

        bool step_frame = false;
        // --- 1. 處理輸入 ---
        if (kbhit()) {
            char k = rlutil::getkey();
            // Debug output for key press
            rlutil::locate(1, SCREEN_HEIGHT - 1);
            rlutil::setColor(rlutil::YELLOW);
            std::cout << "Key Pressed: " << (int)k << " ('" << k << "') ";
            rlutil::setColor(rlutil::WHITE);

            switch (k) {
                case rlutil::KEY_ESCAPE: running = false; break;
                case 'w': case 'W': case rlutil::KEY_UP: well.y -= 1; break;
                case 's': case 'S': case rlutil::KEY_DOWN: well.y += 1; break;
                case 'a': case 'A': case rlutil::KEY_LEFT: well.x -= 1; break;
                case 'd': case 'D': case rlutil::KEY_RIGHT: well.x += 1; break;
                case 'r': case 'R': gravity_multiplier *= -1; break;
                case '+': g_constant += 0.1; break;
                case '-': g_constant -= 0.1; if (g_constant < 0) g_constant = 0; break;
                case ']': gravity_softening += 0.1; break; // 增加重力柔化
                case '[': gravity_softening -= 0.1; if (gravity_softening < 0) gravity_softening = 0; break; // 減少重力柔化
                case '>': time_step_multiplier += 0.1; break; // 增加時間步長倍率
                case '<': time_step_multiplier -= 0.1; if (time_step_multiplier < 0.1) time_step_multiplier = 0.1; break; // 減少時間步長倍率，設最小值
                case 'p': case 'P': paused = !paused; break; // 暫停 (Pause)
                case 'n': case 'N': if (paused) step_frame = true; break; // 單步模擬 (Next frame)
                case 'o': case 'O': { // 衝擊波 (was 'p')
                    const double PULSE_STRENGTH = 0.1; // 進一步降低脈衝強度
                    for (auto& p : particles) {
                        double dx = p.x - well.x;
                        double dy = p.y - well.y;
                        double dist = sqrt(dx * dx + dy * dy);
                        if (dist > 0.1) {
                            p.vx += (dx / dist) * PULSE_STRENGTH;
                            p.vy += (dy / dist) * PULSE_STRENGTH;
                        }
                    }
                    break;
                }
                case ' ': reset_particles(); break;
            }
        }

        if (!paused || step_frame) {
            // --- 2. 更新物理狀態 ---
            for (auto& p : particles) {
                // 1. 計算當前加速度 (a_old)
                std::pair<double, double> acc_old = calculate_acceleration(p.x, p.y, well, g_constant, gravity_multiplier, gravity_softening);
                double ax_old = acc_old.first;
                double ay_old = acc_old.second;

                // 2. 更新位置 (加入 time_step_multiplier)
                double new_x = p.x + p.vx * time_step_multiplier + 0.5 * ax_old * time_step_multiplier * time_step_multiplier;
                double new_y = p.y + p.vy * time_step_multiplier + 0.5 * ay_old * time_step_multiplier * time_step_multiplier;

                // 3. 儲存當前位置為 prev_x, prev_y
                p.prev_x = p.x;
                p.prev_y = p.y;

                // 4. 更新 p.x, p.y 到新位置
                p.x = new_x;
                p.y = new_y;
                
                // 處理邊界環繞
                p.x = fmod(p.x, (double)SCREEN_WIDTH); if (p.x < 0) p.x += SCREEN_WIDTH;
                p.y = fmod(p.y, (double)SCREEN_HEIGHT); if (p.y < 0) p.y += SCREEN_HEIGHT;

                // 5. 計算新位置的加速度 (a_new)
                std::pair<double, double> acc_new = calculate_acceleration(p.x, p.y, well, g_constant, gravity_multiplier, gravity_softening);
                double ax_new = acc_new.first;
                double ay_new = acc_new.second;

                // 6. 更新速度 (加入 time_step_multiplier)
                p.vx += 0.5 * (ax_old + ax_new) * time_step_multiplier;
                p.vy += 0.5 * (ay_old + ay_new) * time_step_multiplier;

                // 限制粒子速度，防止速度過快
                double speed = sqrt(p.vx * p.vx + p.vy * p.vy);
                if (speed > MAX_PARTICLE_SPEED) {
                    p.vx = (p.vx / speed) * MAX_PARTICLE_SPEED;
                    p.vy = (p.vy / speed) * MAX_PARTICLE_SPEED;
                }

                p.history.push_front({(int)p.x, (int)p.y});
                if (p.history.size() > TRAIL_LENGTH) {
                    p.history.pop_back();
                }
            }

            // --- 3. 繪製粒子到後台緩衝區 ---
            for (const auto& p : particles) {
                for (size_t i = 0; i < p.history.size(); ++i) {
                    const auto& pos = p.history[i];
                    if (pos.x >= 0 && pos.x < SCREEN_WIDTH && pos.y >= 0 && pos.y < SCREEN_HEIGHT) {
                        if (i == 0) { // Head
                            double dx = well.x - p.x; double dy = well.y - p.y; double dist = sqrt(dx*dx+dy*dy);
                            double norm_dist = dist / (SCREEN_WIDTH / 2.0);
                            int color_index = static_cast<int>(norm_dist * color_gradient.size());
                            if (color_index < 0) color_index = 0;
                            if (color_index >= static_cast<int>(color_gradient.size())) color_index = color_gradient.size() - 1;
                            int color = color_gradient[color_index];
                            backBuffer[pos.x][pos.y] = {p.display_char, color};
                        } else { // Trail
                            if (backBuffer[pos.x][pos.y].character == ' ') {
                               backBuffer[pos.x][pos.y] = {'.', rlutil::DARKGREY};
                            }
                        }
                    }
                }
            }
        }

        // --- 繪製重力核心 (總是繪製) ---
        int well_x = (int)well.x;
        int well_y = (int)well.y;
        if (well_x >= 0 && well_x < SCREEN_WIDTH && well_y >= 0 && well_y < SCREEN_HEIGHT) {
            int well_color = rlutil::WHITE;
            if (gravity_multiplier > 0) {
                well_color = rlutil::LIGHTBLUE; // 吸引模式用蓝色
            } else if (gravity_multiplier < 0) {
                well_color = rlutil::LIGHTRED; // 排斥模式用红色
            }

            char well_char = '@';
            // 简单脉冲效果：每隔一定帧数改变字符
            if ((frame_count / 5) % 2 == 0) {
                well_char = 'O';
            }

            // 结合大小变化和脉冲
            if (g_constant > 1.5 && well_x > 0 && well_y > 0 && well_x < SCREEN_WIDTH - 1 && well_y < SCREEN_HEIGHT - 1) {
                // 绘制一个2x2的区域表示更强的引力核心
                char big_well_char = (frame_count / 5) % 2 == 0 ? '#' : '*';
                backBuffer[well_x][well_y] = {big_well_char, well_color};
                backBuffer[well_x + 1][well_y] = {big_well_char, well_color};
                backBuffer[well_x][well_y + 1] = {big_well_char, well_color};
                backBuffer[well_x + 1][well_y + 1] = {big_well_char, well_color};
            } else {
                backBuffer[well_x][well_y] = {well_char, well_color};
            }
        }

        // --- 繪製邊界與 HUD (確保在最上層) ---
        for (int x = 0; x < SCREEN_WIDTH; ++x) {
            backBuffer[x][0] = {'-', rlutil::DARKGREY}; // 顶部边界
            backBuffer[x][SCREEN_HEIGHT - 1] = {'-', rlutil::DARKGREY}; // 底部边界
        }
        for (int y = 0; y < SCREEN_HEIGHT; ++y) {
            backBuffer[0][y] = {'|', rlutil::DARKGREY}; // 左侧边界
            backBuffer[SCREEN_WIDTH - 1][y] = {'|', rlutil::DARKGREY}; // 右侧边界
        }
        backBuffer[0][0] = {'+', rlutil::DARKGREY};
        backBuffer[SCREEN_WIDTH - 1][0] = {'+', rlutil::DARKGREY};
        backBuffer[0][SCREEN_HEIGHT - 1] = {'+', rlutil::DARKGREY};
        backBuffer[SCREEN_WIDTH - 1][SCREEN_HEIGHT - 1] = {'+', rlutil::DARKGREY};

        {
            std::stringstream ss;
            ss << std::fixed << std::setprecision(2) << g_constant;
            std::string g_text = "Gravity: " + ss.str();
            std::string mode_text = (gravity_multiplier > 0) ? "Mode: Attract" : "Mode: Repel";
            std::string pause_text = paused ? "PAUSED" : "";
            
            ss.str(""); // 清空 ss
            ss << std::fixed << std::setprecision(2) << time_step_multiplier;
            std::string time_text = "Time: " + ss.str() + "x";

            for (size_t i = 0; i < g_text.length() && (1 + i) < SCREEN_WIDTH; ++i) {
                backBuffer[1 + i][1] = {g_text[i], rlutil::WHITE};
            }
            for (size_t i = 0; i < mode_text.length() && (1 + i) < SCREEN_WIDTH; ++i) {
                backBuffer[1 + i][2] = {mode_text[i], rlutil::WHITE};
            }
            for (size_t i = 0; i < time_text.length() && (1 + i) < SCREEN_WIDTH; ++i) {
                backBuffer[1 + i][3] = {time_text[i], rlutil::WHITE};
            }

            if(paused) {
                int pause_x = SCREEN_WIDTH / 2 - pause_text.length() / 2;
                for (size_t i = 0; i < pause_text.length() && (pause_x + i) < SCREEN_WIDTH; ++i) {
                    backBuffer[pause_x + i][SCREEN_HEIGHT / 2] = {pause_text[i], rlutil::YELLOW};
                }
            }
        }

        // --- 4. 比較緩衝區並繪製到控制台 ---
        for (int y = 0; y < SCREEN_HEIGHT; ++y) {
            for (int x = 0; x < SCREEN_WIDTH; ++x) {
                if (frontBuffer[x][y].character != backBuffer[x][y].character || frontBuffer[x][y].color != backBuffer[x][y].color) {
                    rlutil::locate(x + 1, y + 1);
                    rlutil::setColor(backBuffer[x][y].color);
                    std::cout << backBuffer[x][y].character;
                    frontBuffer[x][y] = backBuffer[x][y];
                }
            }
        }
        rlutil::locate(1, 1);

        // --- 5. 控制幀率 ---
        rlutil::msleep(50);
    }

    rlutil::showcursor();
    return 0;
}