#ifndef PROCMGR_H
#define PROCMGR_H

#include <sys/types.h>

typedef enum {
    PROC_READY,
    PROC_RUNNING,
    PROC_STOPPED,
    PROC_FINISHED
} proc_state_t;

typedef struct {
    int id;
    char name[8];
    pid_t pid;
    proc_state_t state;
    int work_total;
    int work_done;
} pcb_t;

/*
 * Fungsi bertipe int mengembalikan 0 jika berhasil, atau -1 dengan errno jika gagal.
 * Khusus pm_reap: 1 jika sudah selesai, 0 jika masih hidup, -1 jika gagal.
 * pm_resume dan pm_pause memakai ESRCH jika child sudah tiada.
 * work_done dikelola pemanggil. pid menjadi 0 setelah child dipungut.
 * Gunakan PCB baru atau yang sudah selesai saat memanggil pm_spawn.
 * Pemanggil harus membawa PCB yang sama dan menyerahkan waitpid kepada modul.
 */
int pm_spawn(pcb_t *p, int id, const char *name, int work_total);
int pm_resume(pcb_t *p);
int pm_pause(pcb_t *p);
int pm_terminate(pcb_t *p);
int pm_reap(pcb_t *p);
void pm_cleanup_all(pcb_t *procs, int n);

#endif
