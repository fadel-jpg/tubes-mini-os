/* =============================================================================
 * kernel/shell.c - Interactive CLI Shell for Dalfon OS
 * Supports: help, clear, about, banner, echo, ps, thread, reboot, halt
 * ============================================================================= */

#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "thread.h"
#include "sched.h"
#include "sync.h"
#include "deadlock.h"
#include "memory.h"
#include "vfs.h"
#include "fscmd.h"      /* Tahap 7 (VFS) & Tahap 8 (proteksi) */

/* Freestanding string helper functions */
size_t kstrlen(const char *str) {
    size_t len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

int kstrcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

int kstrncmp(const char *s1, const char *s2, size_t n) {
    while (n > 0 && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) {
        return 0;
    }
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

/* Trim leading whitespace */
static const char *skip_spaces(const char *str) {
    while (*str == ' ' || *str == '\t') {
        str++;
    }
    return str;
}

void shell_print_banner(void) {
    vga_print_colored("================================================================================\n", VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
    vga_print_colored("  ____    _    _     _____ ___  _   _    ___  ____  \n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print_colored(" |  _ \\  / \\  | |   |  ___/ _ \\| \\ | |  / _ \\/ ___| \n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print_colored(" | | | |/ _ \\ | |   | |_ | | | |  \\| | | | | \\___ \\ \n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print_colored(" | |_| / ___ \\| |___|  _|| |_| | |\\  | | |_| |___) |\n", VGA_COLOR_LIGHT_BLUE, VGA_COLOR_BLACK);
    vga_print_colored(" |____/_/   \\_\\_____|_|   \\___/|_| \\_|  \\___/|____/   v1.0.0 (x86 32-bit)\n", VGA_COLOR_LIGHT_BLUE, VGA_COLOR_BLACK);
    vga_print_colored("================================================================================\n", VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
    vga_print_colored("Zero-Trace Secure Notes OS | Semua berkas hidup di RAM & lenyap saat reboot.\n", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print_colored("Welcome to Dalfon OS! Type ", VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    vga_print_colored("'help'", VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_print_colored(" to see available commands.\n\n", VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
}

static void cmd_help(void) {
    vga_print_colored("Daftar Perintah (Dalfon OS v1.0.0 - Zero-Trace Secure Notes OS):\n", VGA_COLOR_YELLOW, VGA_COLOR_BLACK);
    vga_print("  help        - Tampilkan pesan bantuan\n");
    vga_print("  clear       - Bersihkan layar terminal\n");
    vga_print("  about       - Tampilkan informasi tentang Dalfon OS\n");
    vga_print("  banner      - Cetak ulang logo ASCII Dalfon OS\n");
    vga_print("  echo <text> - Cetak teks kembali ke terminal\n");
    vga_print("  ps          - Tampilkan tabel status Thread Control Block (TCB)\n");
    vga_print("  thread      - Jalankan demo Tahap 2: kernel thread & perubahan status\n");
    vga_print("  sched       - Jalankan demo Tahap 3: penjadwal Round Robin preemptive\n");
    vga_print("  sync        - Jalankan demo Tahap 4: race condition vs mutex/semaphore\n");
    vga_print("  deadlock    - Jalankan demo Tahap 5: deteksi & pencegahan deadlock\n");
    vga_print("  meminfo     - Tampilkan memori heap terpakai & tersedia (Tahap 6)\n");
    vga_print("  memtest     - Jalankan demo Tahap 6: kmalloc/kfree, coalescing, OOM\n");
    vga_print("  ls          - Daftar berkas: izin, pemilik, ukuran (Tahap 7)\n");
    vga_print("  touch       - Buat berkas kosong: <nama>\n");
    vga_print("  write       - Tulis/timpa isi berkas: <nama> <teks>, \\n = baris baru\n");
    vga_print("  append      - Tambah teks di akhir berkas: <nama> <teks>\n");
    vga_print("  note        - Buat/tulis catatan pribadi otomatis izin 600: <nama> <isi>\n");
    vga_print("  cat         - Tampilkan isi berkas: <nama>\n");
    vga_print("  rm          - Hapus berkas: <nama>\n");
    vga_print("  shred       - Hapus aman (timpa isi RAM 0x00 lalu hapus): <nama>\n");
    vga_print("  stat        - Info ukuran, pemilik, dan izin berkas: <nama>\n");
    vga_print("  chmod       - Ubah izin berkas: <ooo> <nama>, mis. 644\n");
    vga_print("  chown       - Ganti pemilik berkas: <user> <nama> (hanya root)\n");
    vga_print("  df          - Info pemakaian RAMDisk dan heap\n");
    vga_print("  fstest      - Uji otomatis VFS: CRUD, batas ukuran, kebocoran heap\n");
    vga_print("  whoami      - Tampilkan user yang sedang aktif (Tahap 8)\n");
    vga_print("  su          - Pindah user: [user], non-root wajib password\n");
    vga_print("  users       - Daftar akun pengguna, user aktif ditandai\n");
    vga_print("  sectest     - Uji otomatis hak akses dan login\n");
    vga_print("  uptime      - Tampilkan tick timer sejak boot (1 tick = 1 ms, PIT 1000 Hz)\n");
    vga_print("  reboot      - Wipe RAM & mulai ulang sistem lewat PS/2 (hanya root)\n");
    vga_print("  halt        - Wipe RAM & hentikan CPU (hanya root)\n");
    vga_print_colored("  [Navigasi]  - PgUp/PgDn atau Panah Atas/Bawah untuk scroll layar\n", VGA_COLOR_DARK_GREY, VGA_COLOR_BLACK);
}

static void cmd_about(void) {
    vga_print_colored("Dalfon OS Kernel v1.0.0 - Zero-Trace Secure Notes OS\n", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
    vga_print("  Tujuan       : OS Brankas Catatan Sementara (Zero-Trace RAMDisk + Multi-User)\n");
    vga_print("  Architecture : x86 32-bit (i686) Protected Mode\n");
    vga_print("  Boot Standard: GNU Multiboot v1 (0x1BADB002)\n");
    vga_print("  Display      : VGA Text Mode 80x25 @ 0xB8000 (Scrollback 200 baris)\n");
    vga_print("  Input Driver : PS/2 Keyboard Polling (Port 0x60/0x64)\n");
    vga_print("  Thread Mgmt  : TCB Table + ASM Context Switch (New/Ready/Running/Waiting/Terminated)\n");
    vga_print("  Scheduler    : Preemptive Round Robin, PIT IRQ0 1000 Hz, quantum 50 ms\n");
    vga_print("  Sinkronisasi : Mutex & Semaphore blocking (antrean FIFO, status WAITING)\n");
    vga_print("  Deadlock     : Deteksi siklus (wait-for graph) + pencegahan lock ordering\n");
    vga_print("  Memori       : Heap 256 KB first-fit (split & coalesce), aman saat OOM\n");
    vga_print("  Berkas       : VFS RAMDisk 32 berkas, CRUD, note (600), shred & auto-wipe RAM\n");
    vga_print("  Proteksi     : Akun user (root/budi/ani), izin berkas oktal, perintah root-only\n");
}

static void wipe_before_poweroff(void) {
    int wiped = vfs_wipe_all();
    vga_print_colored("[WIPE] ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
    vga_print_int((uint32_t)wiped);
    vga_print(" berkas di RAM telah ditimpa 0x00 (zero-trace).\n");
}

static void cmd_reboot(void) {
    wipe_before_poweroff();
    vga_print_colored("Rebooting system...\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    uint8_t good = 0x02;
    while (good & 0x02) {
        good = inb(0x64);
    }
    outb(0x64, 0xFE);
    __asm__ volatile ("hlt");
}

static void cmd_halt(void) {
    wipe_before_poweroff();
    vga_print_colored("System halted. You can close QEMU now.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    __asm__ volatile ("cli; hlt");
}

void shell_execute(const char *input) {
    const char *cmd = skip_spaces(input);

    /* Ignore empty input */
    if (*cmd == '\0') {
        return;
    }

    if (kstrcmp(cmd, "help") == 0) {
        cmd_help();
    } else if (kstrcmp(cmd, "clear") == 0) {
        vga_clear();
    } else if (kstrcmp(cmd, "about") == 0) {
        cmd_about();
    } else if (kstrcmp(cmd, "banner") == 0) {
        shell_print_banner();
    } else if (kstrcmp(cmd, "ps") == 0) {
        thread_print_table();
    } else if (kstrcmp(cmd, "thread") == 0) {
        thread_run_demo();
    } else if (kstrcmp(cmd, "sched") == 0) {
        sched_run_demo();
    } else if (kstrcmp(cmd, "sync") == 0) {
        sync_run_demo();
    } else if (kstrcmp(cmd, "deadlock") == 0) {
        deadlock_run_demo();
    } else if (kstrcmp(cmd, "meminfo") == 0) {
        mem_print_info();
    } else if (kstrcmp(cmd, "memtest") == 0) {
        mem_run_demo();
    } else if (kstrcmp(cmd, "uptime") == 0) {
        vga_print("Uptime: ");
        vga_print_int(sched_ticks());
        vga_print(" ticks (");
        vga_print_int(sched_ticks() / 1000);
        vga_print(" detik)\n");
    } else if (kstrcmp(cmd, "reboot") == 0) {
        if (fscmd_require_root("reboot")) {     /* Tahap 8: hanya root */
            cmd_reboot();
        }
    } else if (kstrcmp(cmd, "halt") == 0) {
        if (fscmd_require_root("halt")) {       /* Tahap 8: hanya root */
            cmd_halt();
        }
    } else if (kstrncmp(cmd, "echo ", 5) == 0) {
        vga_print(cmd + 5);
        vga_putchar('\n');
    } else if (kstrcmp(cmd, "echo") == 0) {
        vga_putchar('\n');
    } else if (fscmd_try(cmd)) {
        /* perintah berkas/pengguna (Tahap 7 & 8) sudah dijalankan di fscmd.c */
    } else {
        vga_print_colored("Unknown command: '", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
        vga_print_colored(cmd, VGA_COLOR_WHITE, VGA_COLOR_BLACK);
        vga_print_colored("'. Type 'help' for a list of commands.\n", VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK);
    }
}

void shell_run(void) {
    char input_buffer[SHELL_BUFFER_SIZE];

    while (1) {
        fscmd_print_prompt();                   /* "user@dalfon# " / "user@dalfon$ " */

        keyboard_readline(input_buffer, SHELL_BUFFER_SIZE);
        shell_execute(input_buffer);
    }
}
