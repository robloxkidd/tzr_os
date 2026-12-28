#ifndef SYS_CORE_H
#define SYS_CORE_H

#include "gui.h"

extern int mouse_x, mouse_y;
extern uint8_t mouse_btn, prev_mouse_btn;
extern uint32_t desktop_bg;
extern char user_name[24];
extern void poll_devices(void);
extern void flip_buffer(void);
extern void outw(uint16_t port, uint16_t val);

// --- パスワード＆ロック画面管理 ---
char user_pass[24] = "";
int pass_len = 0;
char login_in[24] = "";
int login_len = 0;
int is_locked = 0;
int login_err = 0;

void sys_shutdown(void) {
    // QEMU / Bochs / VirtualBox 用 ACPI シャットダウン信号
    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);
    outw(0x4004, 0x3400);
    while (1) asm volatile ("hlt");
}

void handle_login_key(char c) {
    if (c == '\n') {
        int ok = 1;
        for (int i = 0; i < 24; i++) {
            if (user_pass[i] != login_in[i]) ok = 0;
            if (user_pass[i] == '\0' && login_in[i] == '\0') break;
        }
        if (ok) {
            is_locked = 0;
            login_err = 0;
            login_len = 0;
            login_in[0] = '\0';
        } else {
            login_err = 1;
            login_len = 0;
            login_in[0] = '\0';
        }
    } else if (c == '\b' && login_len > 0) {
        login_in[--login_len] = '\0';
    } else if (c >= 32 && login_len < 16) {
        login_in[login_len++] = c;
        login_in[login_len] = '\0';
    }
}

void render_lock_screen(void) {
    int cx = screen_w / 2;
    int cy = screen_h / 2;

    draw_rect(0, 0, screen_w, screen_h, 0x050811);
    draw_rect(cx - 210, cy - 150, 420, 300, 0x0F172A);
    draw_rect(cx - 210, cy - 150, 420, 3, 0x38BDF8);

    // ユーザーアバター風アイコン
    draw_rect(cx - 36, cy - 115, 72, 72, 0x0284C7);
    draw_text(cx - 24, cy - 90, "PRO", 0xFFFFFF, 2);

    draw_text(cx - 120, cy - 25, user_name, 0xFFFFFF, 2);
    draw_text(cx - 150, cy + 10, "ENTER PASSWORD:", 0x94A3B8, 2);

    // パスワード入力ボックス（伏字 * 表示）
    draw_rect(cx - 150, cy + 38, 300, 36, 0x020617);
    draw_rect(cx - 150, cy + 72, 300, 2, 0x38BDF8);
    char stars[24];
    for (int i = 0; i < login_len; i++) stars[i] = '*';
    stars[login_len] = '\0';
    draw_text(cx - 140, cy + 48, stars, 0xF8FAFC, 2);

    if (login_err) {
        draw_text(cx - 140, cy + 84, "INVALID PASSWORD!", 0xEF4444, 2);
    }

    int clk = (mouse_btn & 1) && !(prev_mouse_btn & 1);
    draw_rect(cx - 80, cy + 110, 160, 32, 0x059669);
    draw_text(cx - 56, cy + 118, "SIGN IN", 0xFFFFFF, 2);
    if (clk && in_rect(mouse_x, mouse_y, cx - 80, cy + 110, 160, 32)) {
        handle_login_key('\n');
    }
}

// --- タスクマネージャー（CPU波形＆メモリ監視） ---
int cpu_hist[40];
int cpu_tick = 0;

void draw_taskmgr(int wx, int wy, int ww, int wh) {
    cpu_tick++;
    if (cpu_tick % 6 == 0) {
        for (int i = 0; i < 39; i++) cpu_hist[i] = cpu_hist[i + 1];
        cpu_hist[39] = 15 + ((cpu_tick * 7) % 45);
    }

    draw_rect(wx + 10, wy + 36, ww - 20, wh - 46, 0x050811);
    draw_text(wx + 18, wy + 44, "CPU USAGE (X86 CORE)", 0x38BDF8, 2);

    // 波形グラフ枠
    int gx = wx + 18, gy = wy + 70, gw = 320, gh = 90;
    draw_rect(gx, gy, gw, gh, 0x0F172A);
    for (int i = 0; i < 40; i++) {
        int bar_h = (cpu_hist[i] * gh) / 100;
        draw_rect(gx + i * 8, gy + gh - bar_h, 6, bar_h, 0x34D399);
    }

    draw_text(wx + 18, wy + 174, "RAM: 14 MB / 128 MB", 0xE2E8F0, 2);
    draw_text(wx + 18, wy + 202, "KERNEL: TZR-PRO 3.0", 0x94A3B8, 2);
    draw_text(wx + 18, wy + 230, "NOTE: F2=SAVE F3=LOAD", 0xFBBF24, 2);
}

#endif
