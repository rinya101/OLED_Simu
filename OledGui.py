import mmap
import pygame

WIDTH = 128
HEIGHT = 64
SCALE = 4

# 共享内存
shm = mmap.mmap(-1, 1024, "OLED_128X64_SHM")

pygame.init()
screen = pygame.display.set_mode((WIDTH * SCALE, HEIGHT * SCALE))
pygame.display.set_caption("OLED 128x64 仿真器 | 右键切换颜色")
clock = pygame.time.Clock()

# ====================== 颜色列表（右键循环切换） ======================
COLORS = [
    (0, 255, 255),   # 0 青色
    (255, 0, 0),     # 1 红色
    (0, 255, 0),     # 2 绿色
    (255, 255, 255), # 3 白色
    (255, 255, 0),   # 4 黄色
    (255, 0, 255),   # 5 紫色
    (255, 165, 0),   # 6 橙色
    (255, 20, 147),  # 7 粉色
]
color_index = 0  # 当前颜色索引

# ====================== 主循环 ======================
while True:
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            exit()

        # 【右键 → 切换全局显示颜色】
        if event.type == pygame.MOUSEBUTTONDOWN:
            if event.button == 3:  # 右键
                color_index = (color_index + 1) % len(COLORS)

    screen.fill((0, 0, 0))
    shm.seek(0)
    buf = shm.read(1024)

    # 绘制OLED像素（使用当前选中的颜色）
    current_color = COLORS[color_index]
    for page in range(8):
        for x in range(128):
            b = buf[page * 128 + x]
            for bit in range(8):
                y = page * 8 + bit
                if b & (1 << bit):
                    pygame.draw.rect(
                        screen,
                        current_color,
                        (x*SCALE, y*SCALE, SCALE-1, SCALE-1)
                    )

    pygame.display.update()
    clock.tick(60)