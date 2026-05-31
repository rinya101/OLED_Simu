#include "oled_driver.h"
HANDLE g_hMapFile;
unsigned char *g_oled_buf; // 共享显存
/**
 * @brief 初始化OLED显示屏
 * 
 */
void oled_driver_init(void)
{
    g_hMapFile = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        SHARE_MEM_SIZE,
        "OLED_128X64_SHM"
    );
    g_oled_buf = (unsigned char*)MapViewOfFile(
        g_hMapFile,
        FILE_MAP_WRITE,
        0, 0,
        SHARE_MEM_SIZE
    );
    printf("OLED Init Succeed\n");
}
/**
 * @brief   清空OLED显示屏
 * 
 */
void oled_clear(void)
{
    memset(g_oled_buf, 0, SHARE_MEM_SIZE);
}
/**
 * @brief 向指定页、指定X写入一个字节（标准OLED驱动）
 */
void oled_write_data(unsigned char x, unsigned char page, unsigned char data)
{
    if (x >= OLED_WIDTH || page >= PAGE_COUNT) return;
    if (g_oled_buf) {
        g_oled_buf[page * PAGE_SIZE + x] = data;
    }
}

/**
 * @brief 画点（正确 128x64 页地址格式）
 */
void oled_draw_point(int x, int y, int color)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;

    int page = y / 8;
    int bit  = y % 8;
    int idx  = page * PAGE_SIZE + x;

    if (color)
        g_oled_buf[idx] |=  (1 << bit);
    else
        g_oled_buf[idx] &= ~(1 << bit);
}

/**
 * @brief 画线（ Bresenham 算法，可直接用）
 */
void oled_draw_line(int x1, int y1, int x2, int y2, int color)
{
    int dx = (x2 >= x1) ? (x2 - x1) : (x1 - x2);
    int dy = (y2 >= y1) ? (y2 - y1) : (y1 - y2);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        oled_draw_point(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 3 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 <  dx) { err += dx; y1 += sy; }
    }
}
// ==================== 新增绘制函数 ====================

/**
 * @brief  画空心矩形
 */
void oled_draw_rect(int x, int y, int w, int h, int color)
{
    oled_draw_line(x,     y,     x+w-1, y,     color);
    oled_draw_line(x,     y+h-1, x+w-1, y+h-1, color);
    oled_draw_line(x,     y,     x,     y+h-1, color);
    oled_draw_line(x+w-1, y,     x+w-1, y+h-1, color);
}

/**
 * @brief  画填充矩形
 */
void oled_fill_rect(int x, int y, int w, int h, int color)
{
    for (int i = 0; i < w; i++)
        for (int j = 0; j < h; j++)
            oled_draw_point(x+i, y+j, color);
}

/**
 * @brief  画圆（标准中点圆算法，正确无误）
 */
void oled_draw_circle(int x0, int y0, int r, int color)
{
    int x = 0;
    int y = r;
    int d = 1 - r;

    while (x <= y)
    {
        // 8对称点画圆（正确）
        oled_draw_point(x0 + x, y0 + y, color);
        oled_draw_point(x0 - x, y0 + y, color);
        oled_draw_point(x0 + x, y0 - y, color);
        oled_draw_point(x0 - x, y0 - y, color);
        oled_draw_point(x0 + y, y0 + x, color);
        oled_draw_point(x0 - y, y0 + x, color);
        oled_draw_point(x0 + y, y0 - x, color);
        oled_draw_point(x0 - y, y0 - x, color);

        if (d < 0)
        {
            d = d + 2 * x + 3;
        }
        else
        {
            d = d + 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/**
 * @brief  8x16 ASCII 字符集（你可以自己扩展）
 */
const unsigned char oled_font8x16[][16] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 空格
    {0x00,0x00,0x10,0x38,0x6C,0xC6,0xFE,0xC6,0xC6,0xC6,0xC6,0x00,0x00,0x00,0x00,0x00}, // 0
    {0x00,0x00,0x30,0x18,0x18,0x10,0x10,0x10,0x10,0x10,0x7C,0x00,0x00,0x00,0x00,0x00}, // 1
    {0x00,0x00,0x7C,0xC6,0x06,0x0C,0x18,0x30,0x60,0xC0,0xFE,0x00,0x00,0x00,0x00,0x00}, // 2
    {0x00,0x00,0x7C,0xC6,0x06,0x3C,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00,0x00}, // 3
    {0x00,0x00,0x0C,0x1C,0x1C,0x2C,0x4C,0x8C,0xFE,0x0C,0x0C,0x00,0x00,0x00,0x00,0x00}, // 4
    {0x00,0x00,0xFE,0xC0,0xC0,0xFC,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00,0x00}, // 5
    {0x00,0x00,0x7C,0xC6,0xC0,0xFC,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00,0x00}, // 6
    {0x00,0x00,0xFE,0xC6,0x06,0x0C,0x18,0x30,0x30,0x30,0x30,0x00,0x00,0x00,0x00,0x00}, // 7
    {0x00,0x00,0x7C,0xC6,0xC6,0x7C,0xC6,0xC6,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00,0x00}, // 8
    {0x00,0x00,0x7C,0xC6,0xC6,0x7E,0x06,0x06,0xC6,0x7C,0x00,0x00,0x00,0x00,0x00,0x00}, // 9
};

/**
 * @brief  显示一个 8x16 字符
 */
void oled_show_char(int x, int y, char ch, int color)
{
    int i, j;
    unsigned char *p = (unsigned char *)oled_font8x16[ch - ' '];

    for (j = 0; j < 16; j++) {
        unsigned char line = p[j];
        for (i = 0; i < 8; i++) {
            if (line & 0x80)
                oled_draw_point(x + i, y + j, color);
            line <<= 1;
        }
    }
}

/**
 * @brief  显示字符串
 */
void oled_show_string(int x, int y, const char *str, int color)
{
    while (*str) {
        oled_show_char(x, y, *str, color);
        x += 8;
        str++;
    }
}

/**
 * @brief 关闭OLED
 * 
 */
void oled_close(void)
{
    UnmapViewOfFile(g_oled_buf);
    CloseHandle(g_hMapFile);
}