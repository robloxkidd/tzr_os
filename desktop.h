#ifndef DESKTOP_H
#define DESKTOP_H

#include "gui.h"
#include "apps.h"
#include "extra_apps.h"
#include "game.h"
#include "installer.h"
#include "sys_core.h"

typedef struct { int open, x, y, w, h; const char* title; } Window;

extern uint32_t* fb;
extern uint32_t pitch_pixels, desktop_bg;
extern int tz_offset, is_locked, mouse_x, mouse_y;
extern uint8_t mouse_btn, prev_mouse_btn;
extern Window wins[8];
extern int z_order[8], active_win, drag_win, drag_ox, drag_oy, start_open;

static inline uint8_t inb(uint16_t port) {
    uint8_t ret; asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port)); return ret;
}
static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
void sys_reboot(void) { outb(0x64, 0xFE); }

uint8_t read_cmos(uint8_t reg) { outb(0x70, reg); return inb(0x71); }
void format_2d(int v, char* d) { d[0] = '0' + (v / 10) % 10; d[1] = '0' + (v % 10); }

void draw_rtc_clock(void) {
    while (read_cmos(0x0A) & 0x80);
    uint8_t sec = read_cmos(0x00), min = read_cmos(0x02), hour = read_cmos(0x04);
    uint8_t day = read_cmos(0x07), mon = read_cmos(0x08), year = read_cmos(0x09);
    uint8_t regB = read_cmos(0x0B);
    if (!(regB & 0x04)) {
        sec  = (sec & 0x0F) + ((sec / 16) * 10);
        min  = (min & 0x0F) + ((min / 16) * 10);
        hour = ((hour & 0x0F) + (((hour & 0x70) / 16) * 10)) | (hour & 0x80);
        day  = (day & 0x0F) + ((day / 16) * 10);
        mon  = (mon & 0x0F) + ((mon / 16) * 10);
        year = (year & 0x0F) + ((year / 16) * 10);
    }
    if (!(regB & 0x02) && (hour & 0x80)) hour = ((hour & 0x7F) + 12) % 24;
    int adj_hour = ((int)hour + tz_offset + 24) % 24;
    char str[20] = "2000/00/00 00:00:00";
    format_2d(year, &str[2]); format_2d(mon, &str[5]); format_2d(day, &str[8]);
    format_2d(adj_hour, &str[11]); format_2d(min, &str[14]); format_2d(sec, &str[17]);
    int bx = screen_w - 328, by = screen_h - 33;
    draw_rect(bx, by, 320, 28, 0x1E293B);
    draw_text(bx + 8, by + 6, str, 0x38BDF8, 2);
}

void play_tone(uint32_t freq, uint32_t dur) {
    if (!freq) return;
    uint32_t div = 1193180 / freq;
    outb(0x43, 0xB6); outb(0x42, div & 0xFF); outb(0x42, (div >> 8) & 0xFF);
    uint8_t t = inb(0x61); if (t != (t | 3)) outb(0x61, t | 3);
    for (volatile uint32_t d = 0; d < dur; d++);
    outb(0x61, inb(0x61) & 0xFC);
}

void play_boot_chime(void) {
    play_tone(523, 8000000); play_tone(659, 8000000);
    play_tone(784, 8000000); play_tone(1046, 18000000);
}

void flip_buffer(void) {
    for (uint32_t y = 0; y < screen_h; y++)
        for (uint32_t x = 0; x < screen_w; x++)
            fb[y * pitch_pixels + x] = backbuffer[y * screen_w + x];
}

void bring_front(int id) {
    active_win = id;
    int pos = 0;
    for (int i = 0; i < 8; i++) if (z_order[i] == id) pos = i;
    for (int i = pos; i < 7; i++) z_order[i] = z_order[i + 1];
    z_order[7] = id;
}

const char kbd_US[128] = {
    0,27,'1','2','3','4','5','6','7','8','9','0','-','=','\b',0,
    'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,
    'a','s','d','f','g','h','j','k','l',';',39,0,0,92,
    'z','x','c','v','b','n','m',',','.','/',0,'*',0,' '
};

uint8_t m_cyc = 0; int8_t m_byte[3];

void poll_devices(void) {
    while (inb(0x64) & 1) {
        uint8_t st = inb(0x64), d = inb(0x60);
        if (st & 0x20) {
            m_byte[m_cyc++] = d;
            if (m_cyc == 3) {
                m_cyc = 0; mouse_btn = m_byte[0] & 7;
                mouse_x += m_byte[1]; mouse_y -= m_byte[2];
                if (mouse_x < 0) mouse_x = 0; if (mouse_y < 0) mouse_y = 0;
                if (mouse_x >= (int)screen_w) mouse_x = screen_w - 1;
                if (mouse_y >= (int)screen_h) mouse_y = screen_h - 1;
            }
        } else if (!(d & 0x80)) {
            char c = kbd_US[d];
            if (inst_step < 5) handle_installer_key(c);
            else if (is_locked) handle_lock_key(c);
            else if (active_win == 0 && br_focus) {
                if (c == '\n') br_focus = 0;
                else if (c == '\b' && br_ulen > 0) br_url[--br_ulen] = '\0';
                else if (c >= 32 && br_ulen < 36) {
                    if (c == ';') c = ':';
                    br_url[br_ulen++] = c; br_url[br_ulen] = '\0';
                }
            } else if (active_win == 1 && wins[1].open) {
                if (c == '\n') term_exec();
                else if (c == '\b' && term_len > 0) term_in[--term_len] = '\0';
                else if (c >= 32 && term_len < 30) {
                    term_in[term_len++] = c; term_in[term_len] = '\0';
                }
            } else if (active_win == 5 && wins[5].open) handle_note_key(c);
        }
    }
}

void draw_start_menu(int clk) {
    if (!start_open) return;
    int mx = 8, my = screen_h - 492, mw = 260, mh = 450;
    if (clk && !in_rect(mouse_x, mouse_y, mx, my, mw, mh) &&
        !in_rect(mouse_x, mouse_y, 8, screen_h - 33, 76, 28)) {
        start_open = 0; return;
    }
    draw_rect(mx - 2, my - 2, mw + 4, mh + 4, 0x38BDF8);
    draw_rect(mx, my, mw, mh, 0x0F172A);
    draw_rect(mx, my, mw, 32, 0x1E293B);
    draw_text(mx + 12, my + 8, user_name, 0x38BDF8, 2);

    const char* items[8] = {"BROWSER", "TERMINAL", "CALC", "SETTINGS", "PAINT", "NOTE", "GAME", "TASKMGR"};
    uint32_t dots[8] = {0x0284C7, 0x059669, 0xD97706, 0x7C3AED, 0xDB2777, 0x0D9488, 0xE11D48, 0x4F46E5};
    for (int i = 0; i < 8; i++) {
        int iy = my + 38 + i * 38;
        int hov = in_rect(mouse_x, mouse_y, mx + 8, iy, mw - 16, 32);
        draw_rect(mx + 8, iy, mw - 16, 32, hov ? 0x1E293B : 0x090D16);
        draw_rect(mx + 14, iy + 8, 16, 16, dots[i]);
        draw_text(mx + 40, iy + 8, items[i], 0xF8FAFC, 2);
        if (clk && hov) { wins[i].open = 1; bring_front(i); start_open = 0; }
    }
    int py = my + 350;
    draw_rect(mx + 10, py - 6, mw - 20, 2, 0x334155);
    int lh = in_rect(mouse_x, mouse_y, mx + 8, py, mw - 16, 40);
    draw_rect(mx + 8, py, mw - 16, 40, lh ? 0x0284C7 : 0x1E293B);
    draw_text(mx + 40, py + 12, "LOCK / LOGOUT", 0xFFFFFF, 2);
    if (clk && lh && pass_len > 0) trigger_logout();

    int by = py + 46;
    int rh = in_rect(mouse_x, mouse_y, mx + 8, by, 118, 42);
    draw_rect(mx + 8, by, 118, 42, rh ? 0xD97706 : 0x78350F);
    draw_text(mx + 18, by + 13, "REBOOT", 0xFFFFFF, 2);
    if (clk && rh) sys_reboot();

    int sh = in_rect(mouse_x, mouse_y, mx + 134, by, 118, 42);
    draw_rect(mx + 134, by, 118, 42, sh ? 0xDC2626 : 0x7F1D1D);
    draw_text(mx + 152, by + 13, "POWER", 0xFFFFFF, 2);
    if (clk && sh) sys_shutdown();
}

#endif
