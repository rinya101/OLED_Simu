# 说明
    本项目为市面上常见 OLED （128x64）显示屏的仿真，使用C语言编写实际驱动程序，在Windows环境下编译运行，使用 PyGame 图形绘制模拟
    关键词：C语言，OLED，仿真，PyGame
    使用方法：
                1. 启动 OledGUI.py 
                2. 运行你写好的 main.c
    注意：  核心函数： void oled_write_data(unsigned char x, unsigned char page, unsigned char data);
            这个函数满足 OLED 显示屏写入操作
          其他函数可以自定义
    
    编译环境相关问题：
        1. 注意 GCC 编译器路径配置
# 多个圆碰撞模型
```C
/**
 *  File: main.c
 */
#include <windows.h>
#include <string.h>
#include <stdio.h>
#include <conio.h>
#include "oled_driver.h"
#include <stdlib.h>
#include <time.h>
#include <math.h>

// ====================== 多圆对象配置 ======================
#define CIRCLE_COUNT  4

typedef struct {
    int x, y;
    int dx, dy;
    int r;
} CircleObject;

static CircleObject circles[CIRCLE_COUNT] = {
    {64, 32,  1,  1, 10},
    {30, 10, -1,  1, 5},
    {90, 20,  1, -1, 7},
    {50, 50, -1, -1, 4},
};

// ====================== 初始化随机方向 ======================
void InitAllCircles(void)
{
    srand((unsigned int)time(NULL));
    for (int i = 0; i < CIRCLE_COUNT; i++)
    {
        circles[i].dx = rand() % 2 == 0 ? 1 : -1;
        circles[i].dy = rand() % 2 == 0 ? 1 : -1;
    }
}

// ====================== 边缘反弹（绝不卡边） ======================
void UpdateCircleEdge(CircleObject *c)
{
    // 预测移动，提前反弹
    if (c->x - c->r + c->dx <= 0 || c->x + c->r + c->dx >= OLED_WIDTH)
        c->dx = -c->dx;

    if (c->y - c->r + c->dy <= 0 || c->y + c->r + c->dy >= OLED_HEIGHT)
        c->dy = -c->dy;

    c->x += c->dx;
    c->y += c->dy;
}

// ====================== 【完美碰撞】真正不粘连算法 ======================
void CheckCircleCollision(CircleObject *a, CircleObject *b)
{
    int dx = a->x - b->x;
    int dy = a->y - b->y;
    int dist_sq = dx*dx + dy*dy;
    int r_sum = a->r + b->r;

    if (dist_sq < r_sum * r_sum)
    {
        // ================= 强制分离（防止粘连） =================
        int dist = (int)sqrt(dist_sq) + 1;
        int overlap = r_sum - dist;
        if (overlap > 0)
        {
            float fx = dx / (float)dist;
            float fy = dy / (float)dist;

            a->x += (int)(fx * overlap);
            a->y += (int)(fy * overlap);
            b->x -= (int)(fx * overlap);
            b->y -= (int)(fy * overlap);
        }

        // ================= 真实物理反弹（不抖动） =================
        int temp_dx = a->dx;
        int temp_dy = a->dy;
        a->dx = b->dx;
        a->dy = b->dy;
        b->dx = temp_dx;
        b->dy = temp_dy;
    }
}

// ====================== 全局更新 ======================
void UpdateAllCircles(void)
{
    oled_clear();

    // 移动
    for (int i = 0; i < CIRCLE_COUNT; i++)
        UpdateCircleEdge(&circles[i]);

    // 碰撞（只算一次，稳定）
    for (int i = 0; i < CIRCLE_COUNT; i++)
        for (int j = i+1; j < CIRCLE_COUNT; j++)
            CheckCircleCollision(&circles[i], &circles[j]);

    // 绘制
    for (int i = 0; i < CIRCLE_COUNT; i++)
        oled_draw_circle(circles[i].x, circles[i].y, circles[i].r, 1);
}

// ======================================================
int main()
{
    oled_driver_init();
    oled_clear();
    InitAllCircles();

    while (1)
    {
        UpdateAllCircles();
        Sleep(10);

        if (_kbhit() && _getch() == 27)
        {
            break;
        }
    }
    return 0;
}
```
# AI生成动画效果演示（有BUG）
```C
#include "oled_driver.h"
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <conio.h>
#include <windows.h>

/* ==============================
 * 【1】动画类型枚举
 * ============================== */
typedef enum {
    ANIM_NONE = 0,
    ANIM_MOVE,        // 平滑移动
    ANIM_SLIDE_IN,    // 滑入动画
    ANIM_FLASH,       // 闪烁动画
    ANIM_BOUNCE,      // 弹跳动画
} AnimType_t;

/* ==============================
 * 【2】GUI 对象结构体
 * ============================== */
typedef struct {
    int x, y;
    int width, height;

    // 动画状态
    AnimType_t current_anim;
    int anim_active;

    // 移动 / 滑入
    int target_x;
    int target_y;

    // 闪烁
    int flash_cnt;
    int flash_speed;

    // 弹跳
    int bounce_step;
    int bounce_height;
} ShapeObj_t;

/* ==============================
 * 启动动画（统一入口）
 * ============================== */
void Anim_Start(ShapeObj_t *obj, AnimType_t anim, int p1, int p2)
{
    obj->current_anim = anim;
    obj->anim_active = 1;

    switch (anim) {
        case ANIM_MOVE:
            obj->target_x = p1;
            obj->target_y = p2;
            break;

        case ANIM_SLIDE_IN:
            obj->x = -obj->width;
            obj->y = p1;
            obj->target_x = p2;
            break;

        case ANIM_FLASH:
            obj->flash_cnt = 0;
            obj->flash_speed = p1;
            break;

        case ANIM_BOUNCE:
            obj->bounce_step = 0;
            obj->bounce_height = p1;
            break;

        default:
            obj->anim_active = 0;
            break;
    }
}

/* ==============================
 * 统一动画更新（核心）
 * ============================== */
void Anim_Update(ShapeObj_t *obj)
{
    if (!obj->anim_active) return;

    switch (obj->current_anim) {
        // ----------------------
        // 平滑移动
        // ----------------------
        case ANIM_MOVE: {
            if (obj->x < obj->target_x) obj->x += 1;
            if (obj->x > obj->target_x) obj->x -= 1;
            if (obj->y < obj->target_y) obj->y += 1;
            if (obj->y > obj->target_y) obj->y -= 1;

            if (obj->x == obj->target_x && obj->y == obj->target_y)
                obj->anim_active = 0;
            break;
        }

        // ----------------------
        // 滑入动画（从左侧外滑入）
        // ----------------------
        case ANIM_SLIDE_IN: {
            if (obj->x < obj->target_x)
                obj->x += 2;
            else
                obj->anim_active = 0;
            break;
        }

        // ----------------------
        // 闪烁动画
        // ----------------------
        case ANIM_FLASH: {
            obj->flash_cnt++;
            if (obj->flash_cnt > 60)
                obj->anim_active = 0;
            break;
        }

        // ----------------------
        // 弹跳动画
        // ----------------------
        case ANIM_BOUNCE: {
            obj->bounce_step++;
            if (obj->bounce_step > 30)
                obj->anim_active = 0;
            break;
        }

        default:
            obj->anim_active = 0;
            break;
    }
}

/* ==============================
 * 绘制对象（自动处理动画显示）
 * ============================== */
void Shape_Draw(ShapeObj_t *obj)
{
    int visible = 1;

    // 闪烁动画：间隔显示
    if (obj->current_anim == ANIM_FLASH && obj->anim_active) {
        if ((obj->flash_cnt / obj->flash_speed) % 2 == 0)
            visible = 0;
    }

    if (visible)
        oled_draw_rect(obj->x, obj->y, obj->width, obj->height, 1);
}

/* ==============================
 * 边界限制
 * ============================== */
int Clamp(int val, int min, int max)
{
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

/* ==============================
 * 主程序
 * ============================== */
int main(void)
{
    oled_driver_init();
    oled_clear();

    // 主控制方块（WASD移动）
    ShapeObj_t box = {
        .x = 40, .y = 20, .width=40,.height=20,
    };

    // 演示GUI 1
    ShapeObj_t gui1 = {
        .x=0,.y=0,.width=20,.height=10,
    };

    // 演示GUI 2
    ShapeObj_t gui2 = {
        .x=80,.y=40,.width=25,.height=12,
    };

    while (1)
    {
        oled_clear();

        // ====================== 按键演示 ======================
        // ====================== 按键演示 ======================
        if (_kbhit()) {
            char key = getch();
            switch (key) {
                // 单独写每个按键，标准 C 语言
                case 'W': case 'w':
                case 'A': case 'a':
                case 'S': case 's':
                case 'D': case 'd': {
                    int tx = box.x;
                    int ty = box.y;

                    if (key == 'W' || key == 'w') ty -= 20;
                    if (key == 'S' || key == 's') ty += 20;
                    if (key == 'A' || key == 'a') tx -= 20;
                    if (key == 'D' || key == 'd') tx += 20;

                    tx = Clamp(tx, 0, OLED_WIDTH - box.width);
                    ty = Clamp(ty, 0, OLED_HEIGHT - box.height);
                    Anim_Start(&box, ANIM_MOVE, tx, ty);
                    break;
                }

                case '1':       // 按1 → 滑入动画
                    Anim_Start(&gui1, ANIM_SLIDE_IN, 10, 5);
                    break;
                case '2':       // 按2 → 闪烁动画
                    Anim_Start(&gui2, ANIM_FLASH, 3, 0);
                    break;
                case '3':       // 按3 → 弹跳动画
                    Anim_Start(&gui1, ANIM_BOUNCE, 8, 0);
                    break;
                case 27:
                    exit(0);
            }
        }

        // 更新所有动画
        Anim_Update(&box);
        Anim_Update(&gui1);
        Anim_Update(&gui2);

        // 绘制所有GUI
        Shape_Draw(&box);
        Shape_Draw(&gui1);
        Shape_Draw(&gui2);

        Sleep(10);
    }

    return 0;
}
```