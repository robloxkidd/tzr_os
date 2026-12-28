#ifndef GAME_H
#define GAME_H

#include "gui.h"

extern int mouse_x, mouse_y;

#define GW 360
#define GH 280
#define COLS 8
#define ROWS 4

int bricks[ROWS][COLS];
int ball_x = 180, ball_y = 200, ball_dx = 3, ball_dy = -3;
int pad_x = 140, pad_w = 80;
int game_score = 0, game_over = 0, game_inited = 0;

void reset_game(void) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            bricks[r][c] = 1;
    ball_x = 180; ball_y = 200; ball_dx = 3; ball_dy = -3;
    game_score = 0; game_over = 0; game_inited = 1;
}

void draw_game(int wx, int wy, int clk, int active) {
    if (!game_inited) reset_game();
    int gx = wx + 12, gy = wy + 38;
    draw_rect(gx, gy, GW, GH, 0x050811);

    char sbuf[16];
    int_to_str(game_score, sbuf);
    draw_text(gx + 8, gy + 6, "SCORE:", 0x94A3B8, 2);
    draw_text(gx + 108, gy + 6, sbuf, 0x38BDF8, 2);

    uint32_t bcols[ROWS] = {0xEF4444, 0xF59E0B, 0x10B981, 0x38BDF8};
    int remain = 0;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (!bricks[r][c]) continue;
            remain++;
            int bx = gx + 8 + c * 43, by = gy + 32 + r * 18;
            draw_rect(bx, by, 39, 14, bcols[r]);
            if (!game_over && ball_x + 8 >= bx && ball_x <= bx + 39 &&
                ball_y + 8 >= by && ball_y <= by + 14) {
                bricks[r][c] = 0; ball_dy = -ball_dy; game_score += 10;
            }
        }
    }
    if (remain == 0) game_over = 2;

    if (active && !game_over) {
        pad_x = mouse_x - gx - pad_w / 2;
        if (pad_x < 4) pad_x = 4;
        if (pad_x > GW - pad_w - 4) pad_x = GW - pad_w - 4;
    }
    draw_rect(gx + pad_x, gy + GH - 20, pad_w, 10, 0x38BDF8);

    if (!game_over) {
        ball_x += ball_dx; ball_y += ball_dy;
        if (ball_x <= 2 || ball_x >= GW - 10) ball_dx = -ball_dx;
        if (ball_y <= 26) ball_dy = -ball_dy;
        if (ball_y + 8 >= GH - 20 && ball_y <= GH - 10 &&
            ball_x + 8 >= pad_x && ball_x <= pad_x + pad_w) {
            ball_dy = -ball_dy; ball_y = GH - 28;
        }
        if (ball_y > GH) game_over = 1;
    }
    draw_rect(gx + ball_x, gy + ball_y, 8, 8, 0xFFFFFF);

    if (game_over) {
        draw_rect(gx + 60, gy + 100, 240, 90, 0x0F172A);
        draw_rect(gx + 60, gy + 100, 240, 2, 0x38BDF8);
        if (game_over == 2) draw_text(gx + 96, gy + 116, "YOU WIN!", 0x34D399, 2);
        else draw_text(gx + 88, gy + 116, "GAME OVER", 0xF87171, 2);
        draw_rect(gx + 110, gy + 148, 140, 30, 0x0284C7);
        draw_text(gx + 132, gy + 155, "RETRY", 0xFFFFFF, 2);
        if (clk && in_rect(mouse_x, mouse_y, gx + 110, gy + 148, 140, 30)) reset_game();
    }
}

#endif
