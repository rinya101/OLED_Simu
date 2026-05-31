#ifndef __OLED_DRIVER_H__
#define __OLED_DRIVER_H__

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#define OLED_WIDTH     128
#define OLED_HEIGHT    64
#define PAGE_COUNT     8
#define PAGE_SIZE      128
#define SHARE_MEM_SIZE 1024
extern unsigned char *g_oled_buf;
HANDLE g_hMapFile;
void oled_driver_init(void);
void oled_clear(void);
void oled_write_data(unsigned char x, unsigned char page, unsigned char data);
/* 非必须 */
void oled_draw_point(int x, int y, int color);
void oled_draw_line(int x1, int y1, int x2, int y2, int color);
void oled_draw_rect(int x, int y, int w, int h, int color);
void oled_fill_rect(int x, int y, int w, int h, int color);
void oled_draw_circle(int x0, int y0, int r, int color);
void oled_show_char(int x, int y, char ch, int color);
void oled_show_string(int x, int y, const char *str, int color);
void oled_close(void);


#endif /* __OLED_DRIVER_H__ */