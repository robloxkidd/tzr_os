#ifndef SYS_CORE_H
#define SYS_CORE_H

#include "gui.h"

extern int mouse_x, mouse_y;
extern uint8_t mouse_btn, prev_mouse_btn;
extern char user_name[24], user_pass[24];
extern int pass_len, is_locked, start_open;
extern void poll_devices(void);
extern void flip_buffer(void);
extern int strcmp(const char* s1, const char* s2);

char lock_in[24] = "";
int lock_len = 0, lock_err = 0;

static inline void outw_sys(uint16_t port, uint16_t val) {
    asm volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}

// ACPI電源オフ（QEMU / VirtualBox / Bochs対応）
void sys_shutdown(void) {
    outw_sys(0x604, 0x2000);
    outw_sys(0xB004, 0x2000);
    outw_sys(0x4004, 0x3400);
    draw_rect(0, 0, screen_w, screen_h, 0x050811);
    draw_text(screen_w / 2 - 220, screen_h / 2 - 16, "IT IS NOW SAFE TO TURN OFF PC", 0x38BDF8, 2);
    flip_buffer();
    while (1) asm volatile ("hlt");
}

void trigger_logout(void) {
    is_locked = 1;
    start_open = 0;
    lock_len = 0;
    lock_in[0] = '\0';
    lock_err = 0;
}

void handle_lock_key(char c) {
    if (c == '\n') {
        if (strcmp(lock_in, user_pass) == 0) {
            is_locked = 0;
            lock_len = 0;
            lock_in[0] = '\0';
            lock_err = 0;
        } else {
            lock_err = 1;
            lock_len = 0;
            lock_in[0] = '\0';
        }
    } else if (c == '\b' && lock_len > 0) {
        lock_in[--lock_len] = '\0';
    } else if (c >= 32 && lock_len < 16) {
        lock_in[lock_len++] = c;
        lock_in[lock_len] = '\0';
        lock_err = 0;
    }
}

// Windows風ロック画面の描画
void render_lock_screen(int clk) {
    int cx = screen_w / 2, cy = screen_h / 2;
    draw_rect(0, 0, screen_w, screen_h, 0x050811);

    // ユーザーアバター円風アイコン＆名前
    draw_rect(cx - 44, cy - 150, 88, 88, 0x0284C7);
    draw_text(cx - 24, cy - 118, "USR", 0xFFFFFF, 2);
    draw_text(cx - 80, cy - 44, user_name, 0xFFFFFF, 2);

    // パスワード入力ボックス（伏せ字 * 表示）
    draw_rect(cx - 160, cy, 320, 42, 0x0F172A);
    draw_rect(cx - 160, cy + 40, 320, 2, 0x38BDF8);
    char stars[24];
    for (int i = 0; i < lock_len; i++) stars[i] = '*';
    stars[lock_len] = '\0';
    draw_text(cx - 148, cy + 13, stars, 0xF8FAFC, 2);
    draw_rect(cx - 148 + lock_len * 16, cy + 11, 2, 20, 0x38BDF8);

    // サインインボタン
    draw_rect(cx - 90, cy + 60, 180, 38, 0x0284C7);
    draw_text(cx - 56, cy + 71, "SIGN IN", 0xFFFFFF, 2);
    if (clk && in_rect(mouse_x, mouse_y, cx - 90, cy + 60, 180, 38)) {
        handle_lock_key('\n');
    }

    if (lock_err) {
        draw_text(cx - 136, cy + 114, "INCORRECT PASSWORD!", 0xF87171, 2);
    }

    // 右下に電源オフボタン
    int sx = screen_w - 160, sy = screen_h - 54;
    draw_rect(sx, sy, 140, 36, 0x7F1D1D);
    draw_text(sx + 14, sy + 10, "SHUTDOWN", 0xFFFFFF, 2);
    if (clk && in_rect(mouse_x, mouse_y, sx, sy, 140, 36)) sys_shutdown();
}

// 8つ目のアプリ：タスクマネージャー
void draw_taskmgr(int wx, int wy, int clk, int* win_opens, int* active_w) {
    draw_text(wx + 16, wy + 40, "ACTIVE PROCESSES (TZR V3.0 PRO)", 0x38BDF8, 2);
    const char* pnames[8] = {
        "BROWSER.EXE", "TERMINAL.EXE", "CALC.EXE", "SETTINGS.EXE",
        "PAINT.EXE", "NOTE.EXE", "BRICK.EXE", "TASKMGR.EXE"
    };
    int row = 0;
    for (int i = 0; i < 8; i++) {
        if (!win_opens[i]) continue;
        int py = wy + 72 + row * 32;
        draw_rect(wx + 16, py, 340, 26, 0x1E293B);
        draw_text(wx + 24, py + 5, pnames[i], 0xF8FAFC, 2);

        // END TASK（強制終了）ボタン
        draw_rect(wx + 276, py + 2, 74, 22, 0xDC2626);
        draw_text(wx + 288, py + 5, "KILL", 0xFFFFFF, 2);
        if (clk && in_rect(mouse_x, mouse_y, wx + 276, py + 2, 74, 22)) {
            win_opens[i] = 0;
            if (*active_w == i) *active_w = -1;
        }
        row++;
    }
}

#endif
