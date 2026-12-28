#include <stddef.h>
#include <stdint.h>
#include "desktop.h"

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
int tz_offset = 9, is_locked = 0;
int mouse_x = 512, mouse_y = 384;
uint8_t mouse_btn = 0, prev_mouse_btn = 0;

Window wins[8] = {
    {0, 140, 40,  520, 320, "TZR BROWSER"},
    {1, 180, 90,  520, 280, "TZR TERMINAL"},
    {0, 700, 80,  260, 295, "TZR CALC"},
    {0, 360, 180, 280, 270, "TZR SETTINGS"},
    {0, 240, 140, 384, 300, "TZR PAINT"},
    {0, 460, 120, 440, 280, "TZR NOTE"},
    {0, 320, 100, 384, 330, "TZR BRICK"},
    {0, 560, 220, 380, 340, "TASK MANAGER"}
};
int z_order[8] = {0, 2, 3, 4, 5, 6, 7, 1};
int active_win = 1, drag_win = -1, drag_ox = 0, drag_oy = 0, start_open = 0;

void update_and_render(void) {
    int clk = (mouse_btn & 1) && !(prev_mouse_btn & 1);
    int rel = !(mouse_btn & 1) && (prev_mouse_btn & 1);
    int hold = (mouse_btn & 1);

    if (is_locked) {
        render_lock_screen(clk);
        for (int i = 0; i < 14; i++) draw_rect(mouse_x, mouse_y + i, 14 - i, 1, 0xFFFFFF);
        draw_rect(mouse_x, mouse_y, 2, 16, 0x38BDF8);
        flip_buffer(); prev_mouse_btn = mouse_btn; return;
    }

    draw_rect(0, 0, screen_w, screen_h, desktop_bg);
    const char* icons[8] = {"WEB", "TERM", "CALC", "SET", "PNT", "NOTE", "GAME", "TASK"};
    uint32_t icols[8] = {0x0284C7, 0x059669, 0xD97706, 0x7C3AED, 0xDB2777, 0x0D9488, 0xE11D48, 0x4F46E5};
    for (int i = 0; i < 8; i++) {
        int iy = 14 + i * 68;
        draw_rect(16, iy, 76, 56, icols[i]);
        draw_text(22, iy + 20, icons[i], 0xFFFFFF, 2);
        if (clk && !start_open && in_rect(mouse_x, mouse_y, 16, iy, 76, 56)) {
            wins[i].open = 1; bring_front(i);
        }
    }

    if (rel) drag_win = -1;
    if (drag_win != -1) { wins[drag_win].x = mouse_x - drag_ox; wins[drag_win].y = mouse_y - drag_oy; }

    int win_opens[8];
    for (int i = 0; i < 8; i++) win_opens[i] = wins[i].open;

    for (int idx = 0; idx < 8; idx++) {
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
        else if (id == 7) {
            draw_taskmgr(w->x, w->y, ac, win_opens, &active_win);
            for (int k = 0; k < 8; k++) wins[k].open = win_opens[k];
        }
    }

    draw_rect(0, screen_h - 38, screen_w, 38, 0x090D16);
    draw_rect(8, screen_h - 33, 76, 28, start_open ? 0x0284C7 : 0x38BDF8);
    draw_text(20, screen_h - 27, "TZR", 0x0F172A, 2);
    if (clk && in_rect(mouse_x, mouse_y, 8, screen_h - 33, 76, 28)) start_open = !start_open;

    int tx = 90;
    for (int i = 0; i < 8; i++) {
        if (!wins[i].open) continue;
        draw_rect(tx, screen_h - 33, 70, 28, (active_win == i) ? 0x334155 : 0x1E293B);
        draw_text(tx + 4, screen_h - 27, icons[i], 0xF8FAFC, 2);
        if (clk && in_rect(mouse_x, mouse_y, tx, screen_h - 33, 70, 28)) { bring_front(i); start_open = 0; }
        tx += 74;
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
    while (1) { poll_devices(); update_and_render(); }
}
