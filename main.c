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