#include <stddef.h>
#include <stdint.h>
#include "gui.h"
#include "apps.h"
#include "extra_apps.h"
#include "game.h"
#include "installer.h"

typedef struct {
    uint32_t flags, mem_lower, mem_upper, boot_device, cmdline;
    uint32_t mods_count, mods_addr, syms[4], mmap_length, mmap_addr;
    uint32_t drives_length, drives_addr, config_table, boot_loader_name;
    uint32_t apm_table, vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t  framebuffer_bpp;
} __attribute__((packed)) multiboot_info_t;

uint32_t* fb;
uint32_t screen_w = 1024, screen_h = 768, pitch_pixels;
uint32_t backbuffer[1024 * 768];
uint32_t desktop_bg = 0x0B1120;
int tz_offset = 9;

int mouse_x = 512, mouse_y = 384;
uint8_t mouse_btn = 0, prev_mouse_btn = 0;

typedef struct { int open, x, y, w, h; const char* title; } Window;

Window wins[7] = {
    {0, 140, 50,  520, 320, "TZR BROWSER"},
    {1, 180, 110, 520, 280, "TZR TERMINAL"},
    {0, 700, 100, 260, 295, "TZR CALC"},
    {0, 360, 200, 280, 270, "TZR SETTINGS"},
    {0, 240, 160, 384, 300, "TZR PAINT"},
    {0, 460, 140, 440, 280, "TZR NOTE"},
    {0, 320, 120, 384, 330, "TZR BRICK"}
};
int z_order[7] = {0, 2, 3, 4, 5, 6, 1};
int active_win = 1, drag_win = -1, drag_ox = 0, drag_oy = 0, start_open = 0;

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
    for (int i = 0; i < 7; i++) if (z_order[i] == id) pos = i;
    for (int i = pos; i < 6; i++) z_order[i] = z_order[i + 1];
    z_order[6] = id;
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
            if (inst_step < 4) handle_installer_key(c);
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
            } else if (active_win == 5 && wins[5].open) {
                handle_note_key(c);
            }
        }
    }
}

void draw_start_menu(int clk) {
    if (!start_open) return;
    int mx = 8, my = screen_h - 436, mw = 240, mh = 394;
    if (clk && !in_rect(mouse_x, mouse_y, mx, my, mw, mh) &&
        !in_rect(mouse_x, mouse_y, 8, screen_h - 33, 76, 28)) {
        start_open = 0; return;
    }
    draw_rect(mx - 2, my - 2, mw + 4, mh + 4, 0x38BDF8);
    draw_rect(mx, my, mw, mh, 0x0F172A);
    draw_rect(mx, my, mw, 32, 0x1E293B);
    draw_text(mx + 12, my + 8, user_name, 0x38BDF8, 2);

    const char* items[7] = {"BROWSER", "TERMINAL", "CALC", "SETTINGS", "PAINT", "NOTE", "GAME"};
    uint32_t dots[7] = {0x0284C7, 0x059669, 0xD97706, 0x7C3AED, 0xDB2777, 0x0D9488, 0xE11D48};
    for (int i = 0; i < 7; i++) {
        int iy = my + 40 + i * 40;
        int hov = in_rect(mouse_x, mouse_y, mx + 8, iy, mw - 16, 34);
        draw_rect(mx + 8, iy, mw - 16, 34, hov ? 0x1E293B : 0x090D16);
        draw_rect(mx + 14, iy + 9, 16, 16, dots[i]);
        draw_text(mx + 40, iy + 9, items[i], 0xF8FAFC, 2);
        if (clk && hov) { wins[i].open = 1; bring_front(i); start_open = 0; }
    }
    int ry = my + 338;
    draw_rect(mx + 10, ry - 8, mw - 20, 2, 0x334155);
    int rh = in_rect(mouse_x, mouse_y, mx + 8, ry, mw - 16, 42);
    draw_rect(mx + 8, ry, mw - 16, 42, rh ? 0xDC2626 : 0x7F1D1D);
    draw_text(mx + 64, ry + 13, "REBOOT", 0xFFFFFF, 2);
    if (clk && rh) sys_reboot();
}

void update_and_render(void) {
    int clk = (mouse_btn & 1) && !(prev_mouse_btn & 1);
    int rel = !(mouse_btn & 1) && (prev_mouse_btn & 1);
    int hold = (mouse_btn & 1);
    draw_rect(0, 0, screen_w, screen_h, desktop_bg);

    const char* icons[7] = {"WEB", "TERM", "CALC", "SET", "PNT", "NOTE", "GAME"};
    uint32_t icols[7] = {0x0284C7, 0x059669, 0xD97706, 0x7C3AED, 0xDB2777, 0x0D9488, 0xE11D48};
    for (int i = 0; i < 7; i++) {
        int iy = 18 + i * 74;
        draw_rect(18, iy, 76, 58, icols[i]);
        draw_text(24, iy + 21, icons[i], 0xFFFFFF, 2);
        if (clk && !start_open && in_rect(mouse_x, mouse_y, 18, iy, 76, 58)) {
            wins[i].open = 1; bring_front(i);
        }
    }

    if (rel) drag_win = -1;
    if (drag_win != -1) { wins[drag_win].x = mouse_x - drag_ox; wins[drag_win].y = mouse_y - drag_oy; }

    for (int idx = 0; idx < 7; idx++) {
        int id = z_order[idx]; Window* w = &wins[id];
        if (!w->open) continue;
        int is_top = (id == active_win);
        if (clk && !start_open && in_rect(mouse_x, mouse_y, w->x, w->y, w->w, w->h)) {
            bring_front(id);
            if (in_rect(mouse_x, mouse_y, w->x + w->w - 28, w->y + 4, 22, 22)) { w->open = 0; continue; }
            if (in_rect(mouse_x, mouse_y, w->x, w->y, w->w - 32, 30)) {
                drag_win = id; drag_ox = mouse_x - w->x; drag_oy = mouse_y - w->y;
            }
        }
        draw_rect(w->x - 2, w->y - 2, w->w + 4, w->h + 4, is_top ? 0x38BDF8 : 0x334155);
        draw_rect(w->x, w->y, w->w, w->h, 0x0F172A);
        draw_rect(w->x, w->y, w->w, 30, is_top ? 0x1E293B : 0x090D16);
        draw_text(w->x + 10, w->y + 7, w->title, 0xFFFFFF, 2);
        draw_rect(w->x + w->w - 28, w->y + 4, 22, 22, 0xEF4444);
        draw_char(w->x + w->w - 24, w->y + 7, 'X', 0xFFFFFF, 2);

        int ac = (clk && is_top && !start_open);
        int ah = (hold && is_top && !start_open && drag_win == -1);
        if (id == 0) draw_browser(w->x, w->y, w->w, w->h, ac);
        else if (id == 1) draw_terminal(w->x, w->y, w->w, w->h);
        else if (id == 2) draw_calc(w->x, w->y, ac);
        else if (id == 3) draw_settings(w->x, w->y, ac);
        else if (id == 4) draw_paint(w->x, w->y, ac, ah);
        else if (id == 5) draw_note(w->x, w->y, w->w, w->h, is_top);
        else if (id == 6) draw_game(w->x, w->y, ac, is_top);
    }

    draw_rect(0, screen_h - 38, screen_w, 38, 0x090D16);
    draw_rect(8, screen_h - 33, 76, 28, start_open ? 0x0284C7 : 0x38BDF8);
    draw_text(20, screen_h - 27, "TZR", 0x0F172A, 2);
    if (clk && in_rect(mouse_x, mouse_y, 8, screen_h - 33, 76, 28)) start_open = !start_open;

    int tx = 90;
    for (int i = 0; i < 7; i++) {
        if (!wins[i].open) continue;
        draw_rect(tx, screen_h - 33, 76, 28, (active_win == i) ? 0x334155 : 0x1E293B);
        draw_text(tx + 6, screen_h - 27, icons[i], 0xF8FAFC, 2);
if (clk && in_rect(mouse_x, mouse_y, tx, screen_h - 33, 76, 28)) { bring_front(i); start_open = 0; }
tx += 80;
}
draw_rtc_clock();
draw_start_menu(clk);
for (int i = 0; i < 14; i++) draw_rect(mouse_x, mouse_y + i, 14 - i, 1, 0xFFFFFF);
draw_rect(mouse_x, mouse_y, 2, 16, 0x38BDF8);
flip_buffer();
prev_mouse_btn = mouse_btn;
}
void kernel_main(multiboot_info_t* mbi) {
fb = (uint32_t*)(uintptr_t)mbi->framebuffer_addr;
screen_w = mbi->framebuffer_width;
screen_h = mbi->framebuffer_height;
pitch_pixels = mbi->framebuffer_pitch / 4;
outb(0x64, 0xA8); outb(0x64, 0x20);
uint8_t st = (inb(0x60) | 2);
outb(0x64, 0x60); outb(0x60, st);
outb(0x64, 0xD4); outb(0x60, 0xF6); inb(0x60);
outb(0x64, 0xD4); outb(0x60, 0xF4); inb(0x60);
run_installer_ui();
while (1) { poll_devices();
update_and_render(); }
}