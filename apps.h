#ifndef APPS_H
#define APPS_H

#include "gui.h"

extern int mouse_x, mouse_y;
extern uint32_t desktop_bg;
extern int tz_offset;
extern void sys_reboot(void);

int strcmp(const char* s1, const char* s2) {
    while (*s1 && (*s1 == *s2)) { s1++; s2++; }
    return *(const unsigned char*)s1 - *(const unsigned char*)s2;
}
void strcpy(char* dst, const char* src) { while ((*dst++ = *src++)); }
int strlen(const char* s) { int l = 0; while (s[l]) l++; return l; }

// 1. ブラウザ
int br_page = 0, br_hist[16], br_hpos = 0, br_hmax = 0;
char br_url[48] = "tzr://home";
int br_ulen = 10, br_focus = 0;

void br_nav(int pid, int rec) {
    br_page = pid;
    if (pid == 0) strcpy(br_url, "tzr://home");
    else if (pid == 1) strcpy(br_url, "tzr://about");
    else strcpy(br_url, "tzr://404");
    br_ulen = strlen(br_url);
    if (rec && br_hpos < 15) { br_hist[++br_hpos] = pid; br_hmax = br_hpos; }
}

void draw_browser(int wx, int wy, int ww, int wh, int clk) {
    int by = wy + 34;
    draw_rect(wx, by, ww, 36, 0x1E293B);
    draw_rect(wx + 8, by + 4, 28, 26, br_hpos > 0 ? 0x334155 : 0x0F172A);
    draw_char(wx + 14, by + 9, 60, 0xFFFFFF, 2);
    if (clk && br_hpos > 0 && in_rect(mouse_x, mouse_y, wx + 8, by + 4, 28, 26)) br_nav(br_hist[--br_hpos], 0);

    draw_rect(wx + 40, by + 4, 28, 26, br_hpos < br_hmax ? 0x334155 : 0x0F172A);
    draw_char(wx + 46, by + 9, 62, 0xFFFFFF, 2);
    if (clk && br_hpos < br_hmax && in_rect(mouse_x, mouse_y, wx + 40, by + 4, 28, 26)) br_nav(br_hist[++br_hpos], 0);

    int ux = wx + 76, uw = ww - 134;
    draw_rect(ux, by + 4, uw, 26, br_focus ? 0x020617 : 0x0F172A);
    draw_text(ux + 6, by + 9, br_url, 0xF8FAFC, 2);
    if (clk) br_focus = in_rect(mouse_x, mouse_y, ux, by + 4, uw, 26);

    draw_rect(wx + ww - 52, by + 4, 44, 26, 0x0284C7);
    draw_text(wx + ww - 46, by + 9, "GO", 0xFFFFFF, 2);
    if (clk && in_rect(mouse_x, mouse_y, wx + ww - 52, by + 4, 44, 26)) {
        br_focus = 0;
        if (strcmp(br_url, "tzr://home") == 0) br_nav(0, 1);
        else if (strcmp(br_url, "tzr://about") == 0) br_nav(1, 1);
        else { br_page = 2; if (br_hpos < 15) { br_hist[++br_hpos] = 2; br_hmax = br_hpos; } }
    }

    int vx = wx + 10, vy = wy + 76, vw = ww - 20, vh = wh - 86;
    draw_rect(vx, vy, vw, vh, 0x090D16);
    if (br_page == 0) {
        draw_text(vx + 16, vy + 20, "TZR PORTAL HOME", 0x38BDF8, 2);
        draw_text(vx + 16, vy + 64, "[ ABOUT TZR OS ]", 0x38BDF8, 2);
        if (clk && in_rect(mouse_x, mouse_y, vx + 16, vy + 64, 260, 20)) br_nav(1, 1);
    } else if (br_page == 1) {
        draw_text(vx + 16, vy + 20, "TZR OS COMPLETE EDITION", 0x34D399, 2);
        draw_text(vx + 16, vy + 64, "[ BACK TO HOME ]", 0x38BDF8, 2);
        if (clk && in_rect(mouse_x, mouse_y, vx + 16, vy + 64, 260, 20)) br_nav(0, 1);
    } else {
        draw_text(vx + 16, vy + 20, "404 NOT FOUND", 0xF87171, 2);
        draw_text(vx + 16, vy + 64, "[ RETURN HOME ]", 0x38BDF8, 2);
        if (clk && in_rect(mouse_x, mouse_y, vx + 16, vy + 64, 250, 20)) br_nav(0, 1);
    }
}

// 2. ターミナル
char term_lines[8][36] = {"TZR SHELL COMPLETE", "TYPE HELP FOR COMMANDS", "", "", "", "", "", ""};
char term_in[32] = "";
int term_len = 0;

void term_push(const char* s) {
    for (int i = 0; i < 7; i++) strcpy(term_lines[i], term_lines[i + 1]);
    strcpy(term_lines[7], s);
}

void term_exec(void) {
    term_push(term_in);
    if (strcmp(term_in, "help") == 0) term_push("CMDS: HELP, INFO, CLEAR, REBOOT");
    else if (strcmp(term_in, "info") == 0) term_push("TZR KERNEL X86 / 7 APPS READY");
    else if (strcmp(term_in, "clear") == 0) { for (int i = 0; i < 8; i++) term_lines[i][0] = '\0'; }
    else if (strcmp(term_in, "reboot") == 0) sys_reboot();
    else if (term_len > 0) term_push("UNKNOWN COMMAND");
    term_len = 0; term_in[0] = '\0';
}

void draw_terminal(int wx, int wy, int ww, int wh) {
    draw_rect(wx + 8, wy + 38, ww - 16, wh - 46, 0x050811);
    for (int i = 0; i < 8; i++) draw_text(wx + 16, wy + 46 + i * 24, term_lines[i], 0x38BDF8, 2);
    draw_text(wx + 16, wy + 46 + 8 * 24, "$", 0x34D399, 2);
    draw_text(wx + 36, wy + 46 + 8 * 24, term_in, 0xFFFFFF, 2);
    draw_rect(wx + 36 + term_len * 16, wy + 46 + 8 * 24, 10, 16, 0x34D399);
}

// 3. 電卓
int calc_cur = 0, calc_acc = 0;
char calc_op = 0;

void draw_calc(int wx, int wy, int clk) {
    char buf[16];
    int_to_str(calc_cur, buf);
    draw_rect(wx + 16, wy + 42, 228, 40, 0x020617);
    draw_text(wx + 24, wy + 54, buf, 0x38BDF8, 2);

    const char* keys[16] = {"7","8","9","/","4","5","6","*","1","2","3","-","C","0","=","+"};
    for (int i = 0; i < 16; i++) {
        int bx = wx + 16 + (i % 4) * 58, by = wy + 92 + (i / 4) * 48;
        draw_rect(bx, by, 52, 42, 0x1E293B);
        draw_text(bx + 18, by + 13, keys[i], 0xFFFFFF, 2);
        if (clk && in_rect(mouse_x, mouse_y, bx, by, 52, 42)) {
            char k = keys[i][0];
            if (k >= '0' && k <= '9') calc_cur = calc_cur * 10 + (k - '0');
            else if (k == 'C') { calc_cur = 0; calc_acc = 0; calc_op = 0; }
            else if (k == '=') {
                if (calc_op == '+') calc_cur = calc_acc + calc_cur;
                else if (calc_op == '-') calc_cur = calc_acc - calc_cur;
                else if (calc_op == '*') calc_cur = calc_acc * calc_cur;
                else if (calc_op == '/' && calc_cur != 0) calc_cur = calc_acc / calc_cur;
                calc_op = 0;
            } else { calc_acc = calc_cur; calc_cur = 0; calc_op = k; }
        }
    }
}

// 4. 設定
void draw_settings(int wx, int wy, int clk) {
    draw_text(wx + 16, wy + 40, "THEME COLOR", 0x94A3B8, 2);
    uint32_t cols[4] = {0x0B1120, 0x064E3B, 0x3B0764, 0x450A0A};
    const char* names[4] = {"NAVY", "EMERALD", "PURPLE", "CRIMSON"};
    for (int i = 0; i < 4; i++) {
        int bx = wx + 16 + (i % 2) * 124, by = wy + 66 + (i / 2) * 38;
        draw_rect(bx, by, 116, 32, cols[i]);
        draw_rect(bx, by, 116, 2, desktop_bg == cols[i] ? 0x38BDF8 : 0x334155);
        draw_text(bx + 10, by + 8, names[i], 0xFFFFFF, 2);
        if (clk && in_rect(mouse_x, mouse_y, bx, by, 116, 32)) desktop_bg = cols[i];
    }

    draw_text(wx + 16, wy + 154, "TIMEZONE OFFSET", 0x94A3B8, 2);
    int offsets[4] = {9, 0, -5, 1};
    const char* tz_names[4] = {"JST +9", "UTC +0", "EST -5", "CET +1"};
    for (int i = 0; i < 4; i++) {
        int bx = wx + 16 + (i % 2) * 124, by = wy + 180 + (i / 2) * 38;
        draw_rect(bx, by, 116, 32, (tz_offset == offsets[i]) ? 0x0284C7 : 0x1E293B);
        draw_text(bx + 14, by + 8, tz_names[i], 0xFFFFFF, 2);
        if (clk && in_rect(mouse_x, mouse_y, bx, by, 116, 32)) tz_offset = offsets[i];
    }
}

#endif
