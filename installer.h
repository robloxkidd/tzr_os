#ifndef INSTALLER_H
#define INSTALLER_H

#include "gui.h"

extern int mouse_x, mouse_y;
extern uint8_t mouse_btn, prev_mouse_btn;
extern uint32_t desktop_bg;
extern int is_locked;
extern void poll_devices(void);
extern void flip_buffer(void);
extern void play_boot_chime(void);

char user_name[24] = "TZR-USER";
int user_len = 8;
char user_pass[24] = "";
int pass_len = 0;
int inst_step = 0, inst_prog = 0;

void handle_installer_key(char c) {
    if (inst_step == 2) {
        if (c == '\b' && user_len > 0) user_name[--user_len] = '\0';
        else if (c >= 32 && user_len < 16) {
            user_name[user_len++] = c;
            user_name[user_len] = '\0';
        }
    } else if (inst_step == 3) {
        if (c == '\b' && pass_len > 0) user_pass[--pass_len] = '\0';
        else if (c >= 32 && pass_len < 16) {
            user_pass[pass_len++] = c;
            user_pass[pass_len] = '\0';
        }
    }
}

void run_installer_ui(void) {
    int wx = 212, wy = 144, ww = 600, wh = 460;
    while (inst_step < 5) {
        poll_devices();
        int clk = (mouse_btn & 1) && !(prev_mouse_btn & 1);

        draw_rect(0, 0, screen_w, screen_h, 0x050811);
        draw_rect(wx - 2, wy - 2, ww + 4, wh + 4, 0x38BDF8);
        draw_rect(wx, wy, ww, wh, 0x0F172A);
        draw_rect(wx, wy, ww, 40, 0x1E293B);
        draw_text(wx + 16, wy + 12, "TZR OS V3.0 PRO SETUP", 0x38BDF8, 2);

        if (inst_step == 0) {
            draw_text(wx + 32, wy + 70, "WELCOME TO TZR OS V3.0 PRO", 0xFFFFFF, 2);
            draw_text(wx + 32, wy + 120, "CLICK NEXT TO CONFIGURE SYSTEM", 0x94A3B8, 2);
            draw_rect(wx + ww - 150, wy + wh - 60, 126, 40, 0x0284C7);
            draw_text(wx + ww - 130, wy + wh - 48, "NEXT", 0xFFFFFF, 2);
            if (clk && in_rect(mouse_x, mouse_y, wx + ww - 150, wy + wh - 60, 126, 40)) inst_step = 1;
        } else if (inst_step == 1) {
            draw_text(wx + 32, wy + 64, "STEP 1: SELECT DESKTOP THEME", 0xFFFFFF, 2);
            uint32_t cols[4] = {0x0B1120, 0x064E3B, 0x3B0764, 0x450A0A};
            const char* names[4] = {"CYBER NAVY", "MATRIX EMERALD", "DEEP PURPLE", "CRIMSON DARK"};
            for (int i = 0; i < 4; i++) {
                int by = wy + 110 + i * 52;
                int sel = (desktop_bg == cols[i]);
                draw_rect(wx + 32, by, 320, 42, cols[i]);
                draw_rect(wx + 32, by, 320, 2, sel ? 0x38BDF8 : 0x334155);
                draw_text(wx + 48, by + 13, names[i], sel ? 0x38BDF8 : 0xE2E8F0, 2);
                if (clk && in_rect(mouse_x, mouse_y, wx + 32, by, 320, 42)) desktop_bg = cols[i];
            }
            draw_rect(wx + ww - 150, wy + wh - 60, 126, 40, 0x0284C7);
            draw_text(wx + ww - 130, wy + wh - 48, "NEXT", 0xFFFFFF, 2);
            if (clk && in_rect(mouse_x, mouse_y, wx + ww - 150, wy + wh - 60, 126, 40)) inst_step = 2;
        } else if (inst_step == 2) {
            draw_text(wx + 32, wy + 64, "STEP 2: ENTER YOUR USERNAME", 0xFFFFFF, 2);
            draw_rect(wx + 32, wy + 130, 380, 44, 0x020617);
            draw_rect(wx + 32, wy + 172, 380, 2, 0x38BDF8);
            draw_text(wx + 44, wy + 144, user_name, 0xF8FAFC, 2);
            draw_rect(wx + 44 + user_len * 16, wy + 142, 2, 20, 0x38BDF8);

            draw_rect(wx + ww - 150, wy + wh - 60, 126, 40, 0x0284C7);
            draw_text(wx + ww - 130, wy + wh - 48, "NEXT", 0xFFFFFF, 2);
            if (clk && in_rect(mouse_x, mouse_y, wx + ww - 150, wy + wh - 60, 126, 40)) inst_step = 3;
        } else if (inst_step == 3) {
            draw_text(wx + 32, wy + 64, "STEP 3: SET LOGIN PASSWORD", 0xFFFFFF, 2);
            draw_text(wx + 32, wy + 100, "(LEAVE EMPTY FOR NO PASSWORD)", 0x94A3B8, 2);
            draw_rect(wx + 32, wy + 140, 380, 44, 0x020617);
            draw_rect(wx + 32, wy + 182, 380, 2, 0x38BDF8);

            char stars[24];
            for (int i = 0; i < pass_len; i++) stars[i] = '*';
            stars[pass_len] = '\0';
            draw_text(wx + 44, wy + 154, stars, 0xF8FAFC, 2);
            draw_rect(wx + 44 + pass_len * 16, wy + 152, 2, 20, 0x38BDF8);

            draw_rect(wx + ww - 170, wy + wh - 60, 146, 40, 0x059669);
            draw_text(wx + ww - 154, wy + wh - 48, "INSTALL", 0xFFFFFF, 2);
            if (clk && in_rect(mouse_x, mouse_y, wx + ww - 170, wy + wh - 60, 146, 40)) inst_step = 4;
        } else if (inst_step == 4) {
            draw_text(wx + 32, wy + 80, "INSTALLING TZR OS V3.0 PRO...", 0x38BDF8, 2);
            int bw = 520;
            draw_rect(wx + 32, wy + 180, bw, 24, 0x020617);
            draw_rect(wx + 32, wy + 180, (bw * inst_prog) / 100, 24, 0x34D399);
            inst_prog++;
            for (volatile int d = 0; d < 900000; d++);
            if (inst_prog > 100) {
                play_boot_chime();
                if (pass_len > 0) is_locked = 1;
                inst_step = 5;
            }
        }

        for (int i = 0; i < 14; i++) draw_rect(mouse_x, mouse_y + i, 14 - i, 1, 0xFFFFFF);
        draw_rect(mouse_x, mouse_y, 2, 16, 0x38BDF8);
        flip_buffer();
        prev_mouse_btn = mouse_btn;
    }
}

#endif
