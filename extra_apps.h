#ifndef EXTRA_APPS_H
#define EXTRA_APPS_H

#include "gui.h"

extern int mouse_x, mouse_y;

// 5. ペイント
#define PAINT_W 360
#define PAINT_H 220
uint32_t canvas[PAINT_W * PAINT_H];
uint32_t pen_color = 0x38BDF8;
int paint_inited = 0;

void clear_canvas(void) {
    for (int i = 0; i < PAINT_W * PAINT_H; i++) canvas[i] = 0x050811;
}

void draw_paint(int wx, int wy, int clk, int hold) {
    if (!paint_inited) { clear_canvas(); paint_inited = 1; }
    uint32_t pal[5] = {0xFFFFFF, 0x38BDF8, 0x34D399, 0xFBBF24, 0xEF4444};
    for (int i = 0; i < 5; i++) {
        int px = wx + 12 + i * 36, py = wy + 36;
        draw_rect(px, py, 28, 22, pal[i]);
        if (pen_color == pal[i]) draw_rect(px, py + 24, 28, 2, 0xFFFFFF);
        if (clk && in_rect(mouse_x, mouse_y, px, py, 28, 22)) pen_color = pal[i];
    }

    int clx = wx + 296, cly = wy + 36;
    draw_rect(clx, cly, 64, 22, 0x334155);
    draw_text(clx + 8, cly + 3, "CLR", 0xFFFFFF, 2);
    if (clk && in_rect(mouse_x, mouse_y, clx, cly, 64, 22)) clear_canvas();

    int cx = wx + 12, cy = wy + 66;
    if (hold && in_rect(mouse_x, mouse_y, cx, cy, PAINT_W - 1, PAINT_H - 1)) {
        int lx = mouse_x - cx, ly = mouse_y - cy;
        for (int dy = -2; dy <= 2; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                int tx = lx + dx, ty = ly + dy;
                if (tx >= 0 && tx < PAINT_W && ty >= 0 && ty < PAINT_H) {
                    canvas[ty * PAINT_W + tx] = pen_color;
                }
            }
        }
    }

    for (int j = 0; j < PAINT_H; j++)
        for (int i = 0; i < PAINT_W; i++)
            if (cy + j < (int)screen_h && cx + i < (int)screen_w)
                backbuffer[(cy + j) * screen_w + (cx + i)] = canvas[j * PAINT_W + i];
}

// 6. メモ帳
char note_buf[10][28];
int note_row = 0, note_col = 0;

void handle_note_key(char c) {
    if (c == '\n') {
        if (note_row < 9) { note_row++; note_col = 0; }
    } else if (c == '\b') {
        if (note_col > 0) note_buf[note_row][--note_col] = '\0';
        else if (note_row > 0) {
            note_row--; note_col = 0;
            while (note_buf[note_row][note_col]) note_col++;
        }
    } else if (c >= 32 && note_col < 25) {
        note_buf[note_row][note_col++] = c;
        note_buf[note_row][note_col] = '\0';
    }
}

void draw_note(int wx, int wy, int ww, int wh, int active) {
    draw_rect(wx + 10, wy + 36, ww - 20, wh - 46, 0x050811);
    for (int r = 0; r < 10; r++) draw_text(wx + 18, wy + 44 + r * 22, note_buf[r], 0xF8FAFC, 2);
    if (active) draw_rect(wx + 18 + note_col * 16, wy + 44 + note_row * 22, 10, 16, 0x38BDF8);
}

#endif
