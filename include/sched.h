#ifndef SCHED_H
#define SCHED_H

#include <stdint.h>

typedef struct {
    uint32_t switches;     /* total context switch (semua penyebab) */
    uint32_t preemptions;  /* context switch yang dipicu timer (quantum habis) */
    uint32_t blocks;       /* thread yang diblokir (mutex terkunci / shell menunggu worker) */
} sched_stats_t;

/* Dipanggil dari ISR timer (IRQ0) setiap 1 tick */
void     sched_tick(void);
void     sched_note_switch(void);
void     sched_trace_event(int prev, int next, const char *why);
int      sched_preempt_active(void);

/* Kendali scheduler preemptive Round Robin */
void     sched_start(uint32_t quantum_ticks, int trace);
void     sched_stop(void);
uint32_t sched_ticks(void);
void     sched_stats_reset(void);
sched_stats_t sched_stats(void);

/* Blokir thread saat ini (WAITING) / bangunkan thread. Pemanggil harus IF=0. */
void     sched_block(void *obj, const char *reason);
void     sched_wake(int tid, const char *reason);

/* Penantian selesai-nya worker demo (pengganti semaphore "done"):
 *   sched_wait_done()   : blokir thread pemanggil (shell) sampai *remaining == 0.
 *   sched_signal_done() : dipanggil tiap worker saat selesai; *remaining--, dan jika sudah 0
 *                         thread yang menunggu pada counter itu dibangunkan. */
void     sched_wait_done(volatile int *remaining);
void     sched_signal_done(volatile int *remaining);

/* Demo Tahap 3 */
void     sched_run_demo(void);

#endif /* SCHED_H */
