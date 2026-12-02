<div align="center">

# 🖥️ Dalfon OS v1.0.0 — Zero-Trace Secure Notes OS (x86 32-bit Bare-Metal)

**Sistem operasi bare-metal x86 32-bit (i686) yang dirancang sebagai *OS Brankas Catatan Sementara (Zero-Trace / Amnesic Notes OS)*: pengguna (`root`, `budi`, `ani`) dapat menyimpan catatan pribadi maupun bersama di RAMDisk dengan kontrol hak akses ala UNIX, dan seluruh data otomatis ditimpa nol (`0x00`) serta lenyap tanpa jejak saat sistem dimatikan atau di-reboot.**

![Language](https://img.shields.io/badge/Language-C%20%7C%20NASM%20Assembly-00599C?style=flat-square&logo=c&logoColor=white)
![Architecture](https://img.shields.io/badge/Architecture-x86%2032--bit%20(i686)-4A5568?style=flat-square)
![Boot](https://img.shields.io/badge/Bootloader-GNU%20Multiboot%20v1-805AD5?style=flat-square)
![Emulator](https://img.shields.io/badge/Emulator-QEMU-E53E3E?style=flat-square)

</div>

---

## Struktur Direktori

```text
mini-os/
├── Makefile                # Build system (build, run, iso, clean)
├── linker.ld               # Linker script untuk memuat kernel di memori fisik 1MB (0x100000)
├── setup.sh                # Script bash pengecekan & instalasi otomatis toolchain di Linux/WSL
├── boot/
│   └── boot.asm            # Header Multiboot v1, stack 16KB, _start, context_switch, & ISR/IRQ0 stubs
├── kernel/
│   ├── kernel.c            # Fungsi kernel_main(), verifikasi Multiboot, dan inisialisasi sistem
│   ├── shell.c             # Interactive CLI Shell (parser & handler perintah)
│   ├── thread.c            # Tahap 2: Pengelolaan Kernel Thread (TCB, context switch, 5 status thread)
│   ├── idt.c               # Tahap 3: GDT, IDT (Exception 0-31 + IRQ0), remap PIC 8259, & PIT 1000 Hz
│   ├── sched.c             # Tahap 3: Preemptive Round Robin Scheduler berbasis Timer Interrupt (IRQ0)
│   ├── sync.c              # Tahap 4: Sinkronisasi Mutex & Counting/Binary Semaphore (antrean FIFO)
│   ├── deadlock.c          # Tahap 5: Demo deadlock (mutex berlawanan), deteksi wait-for graph, & pencegahan lock ordering
│   ├── memory.c            # Tahap 6: Alokator memori dinamis (kmalloc/kfree, first-fit, split & coalesce, aman saat OOM)
│   ├── vfs.c               # Tahap 7: VFS RAMDisk (32 berkas, CRUD teks, isi di heap kmalloc, izin oktal)
│   ├── security.c          # Tahap 8: akun user (root/budi/ani), hash password djb2, login (su)
│   └── fscmd.c             # Tahap 7 & 8: perintah CLI berkas/pengguna + uji otomatis fstest & sectest
├── drivers/
│   ├── vga.c               # Driver layar VGA Text Mode (80x25 @ 0xB8000, scrolling, kursor, warna)
│   └── keyboard.c          # Driver input PS/2 Keyboard berbasis polling (Port 0x60 & 0x64)
├── include/
│   ├── vga.h               # Header deklarasi fungsi VGA & port I/O (inb/outb)
│   ├── keyboard.h          # Header deklarasi fungsi keyboard PS/2
│   ├── thread.h            # Header struktur data Thread Control Block (TCB) & status thread
│   ├── idt.h               # Header GDT/IDT & timer frekuensi PIT (1000 Hz)
│   ├── irq.h               # Header helper critical section interrupt (irq_save, irq_restore, cli, sti)
│   ├── sched.h             # Header API Preemptive Round Robin Scheduler
│   ├── sync.h              # Header struktur data waitq_t, mutex_t, dan semaphore_t
│   ├── vfs.h               # Header API VFS RAMDisk & kode error (ENOENT, EACCES, ...)
│   ├── security.h          # Header API akun user & autentikasi
│   ├── fscmd.h             # Header perintah CLI berkas/pengguna
│   └── shell.h             # Header deklarasi fungsi CLI shell & utilitas string
├── tests/
│   └── test_vfs.c          # Uji VFS & proteksi tanpa QEMU (make test-vfs)
├── docs/
│   └── Tahap7-8.md         # Catatan desain, urutan demo, tanya-jawab Tahap 7 & 8
└── README.md               # Dokumentasi proyek
```

---

## Persyaratan Toolchain (Linux / WSL)

Untuk melakukan kompilasi dan menjalankan Dalfon OS di **WSL (Windows Subsystem for Linux)** atau **Ubuntu/Debian**, pastikan paket berikut terinstal:

- `gcc` (kompilasi C target 32-bit `-m32` freestanding)
- `nasm` (assembler untuk `boot.asm`)
- `binutils` (`ld` linker)
- `make` (build automation)
- `qemu-system-x86` (`qemu-system-i386` emulator)

### Setup Otomatis
Jalankan script `setup.sh` untuk memeriksa dan menginstal seluruh dependensi secara otomatis:

```bash
cd mini-os
chmod +x setup.sh
./setup.sh
```

---

## Cara Build & Menjalankan di QEMU

### 1. Build Kernel Binary (`bin/kernel.bin`)
```bash
make build
```

### 2. Jalankan Langsung di QEMU (Direct Multiboot)
```bash
make run
# Atau jalankan manual:
qemu-system-i386 -kernel bin/kernel.bin
```

### 3. Membersihkan File Hasil Build
```bash
make clean
```

---

## Daftar Perintah CLI Shell (`user@dalfon# `)

Saat **Dalfon OS v1.0.0** menyala, Anda akan disambut oleh logo ASCII `DALFON OS` dan prompt interaktif `root@dalfon# ` (root) atau `user@dalfon$ ` (user biasa). Berikut adalah perintah yang didukung:

| Perintah | Tahap | Deskripsi |
| :--- | :---: | :--- |
| `help` | Tahap 1 | Menampilkan daftar seluruh perintah yang tersedia di Dalfon OS. |
| `clear` | Tahap 1 | Membersihkan layar terminal VGA dan mengembalikan kursor ke kiri atas. |
| `about` | Tahap 1 | Menampilkan informasi arsitektur dan spesifikasi Dalfon OS. |
| `banner` | Tahap 1 | Menampilkan kembali logo ASCII art Dalfon OS. |
| `echo <teks>` | Tahap 1 | Mencetak kembali teks argumen ke layar terminal. |
| `ps` | Tahap 2 | Menampilkan tabel status **Thread Control Block (TCB)** beserta `Step`, `Ticks`, dan `Stack Ptr` (`ESP`). |
| `thread` | Tahap 2 | Menjalankan pengujian **Tahap 2**: membuat 2 kernel thread berbeda (`worker-prime` & `worker-sensor`) dan mendemonstrasikan 5 status thread (`NEW`, `READY`, `RUNNING`, `WAITING`, `TERMINATED`). |
| `sched` | Tahap 3 | Menjalankan pengujian **Tahap 3 (Preemptive Round Robin Scheduler)**: 3 worker *CPU-bound* tanpa `yield()` dipaksa bergantian oleh *timer interrupt* PIT IRQ0 (quantum 50 ms). |
| `uptime` | Tahap 3 | Menampilkan jumlah *timer ticks* (ms) dan detik sejak sistem *booting*. |
| `sync` | Tahap 4 | Menjalankan pengujian **Tahap 4 (Sinkronisasi)**: membandingkan hasil operasi *shared counter* 2 thread (4.000.000 increment) tanpa sinkronisasi (*race condition*) vs dengan **Mutex** & **Semaphore** (*konsisten*). |
| `deadlock` | Tahap 5 | Menjalankan pengujian **Tahap 5 (Deadlock)**: 2 thread memakai 2 mutex dengan urutan berlawanan hingga *deadlock*, mendeteksinya lewat *wait-for graph*, lalu membuktikan **lock ordering** mencegahnya. |
| `meminfo` | Tahap 6 | Menampilkan kondisi heap kernel: rentang alamat, memori **terpakai** dan **tersedia**, jumlah blok, dan statistik alokasi. |
| `memtest` | Tahap 6 | Menjalankan pengujian **Tahap 6 (Alokator Memori)**: `kmalloc`/`kfree`, perubahan memori terpakai/tersedia, *coalescing*, penanganan **Out of Memory** tanpa crash, dan penolakan `kfree` tidak valid. |
| `ls` | Tahap 7 | Menampilkan daftar berkas di **RAMDisk**: izin, pemilik, ukuran, dan nama. |
| `touch <n>` | Tahap 7 | Membuat berkas kosong bernama `<n>` (nama ≤ 23 karakter: huruf, angka, `.`, `_`, `-`). |
| `write <n> <teks>` | Tahap 7 | Menulis atau **menimpa** isi berkas (`\n` = baris baru). Isi lama tetap aman bila penulisan gagal. |
| `append <n> <teks>` | Tahap 7 | **Menambah** teks di akhir berkas tanpa menghapus isi lama. |
| `note <n> <isi>` | Tahap 7 & 8 | Membuat/menulis **catatan pribadi** yang otomatis terkunci izin `600` (`rw-------`). |
| `cat <n>` | Tahap 7 | Menampilkan isi berkas. |
| `rm <n>` | Tahap 7 | Menghapus berkas dan mengembalikan memorinya ke heap (`kfree`). |
| `shred <n>` | Tahap 7 & 8 | **Hapus aman (zero-trace)**: menimpa seluruh isi berkas di RAM dengan `0x00` sebelum `kfree`. |
| `stat <n>` | Tahap 7 | Menampilkan ukuran, pemilik, dan izin satu berkas. |
| `chmod <ooo> <n>` | Tahap 7 & 8 | Mengubah **izin** berkas dengan 3 digit oktal, mis. `644` (4 = baca, 2 = tulis; digit pertama pemilik, ketiga pengguna lain). Hanya pemilik atau root. |
| `chown <user> <n>` | Tahap 7 & 8 | Mengganti **pemilik** berkas. Hanya root. |
| `df` | Tahap 7 | Menampilkan pemakaian RAMDisk (jumlah berkas, byte data) dan heap kernel. |
| `fstest` | Tahap 7 | Menjalankan pengujian **Tahap 7 (VFS)**: CRUD, batas ukuran 4096 byte (`EFBIG`), nama tidak valid, isi lama aman saat gagal tulis, dan **tanpa kebocoran heap**. |
| `whoami` | Tahap 8 | Menampilkan **user yang sedang aktif** (nama dan uid). |
| `su [user]` | Tahap 8 | Berpindah user. Root pindah **tanpa password**; user biasa wajib password (tampil `*`). Tanpa argumen = ke `root`. |
| `users` | Tahap 8 | Menampilkan daftar akun (`root`, `budi`, `ani`); user aktif ditandai `<- aktif`. |
| `sectest` | Tahap 8 | Menjalankan pengujian **Tahap 8 (Proteksi)**: matriks izin root/budi/ani, aturan `chmod`/`chown`, dan login benar/salah. |
| `reboot` | Tahap 1 | Menimpa nol seluruh berkas di RAM (*auto-wipe*) lalu melakukan *warm reboot* lewat PS/2 (`0x64`). **Hanya root** (Tahap 8). |
| `halt` | Tahap 1 | Menimpa nol seluruh berkas di RAM (*auto-wipe*) lalu menghentikan CPU (`cli; hlt`). **Hanya root** (Tahap 8). |

