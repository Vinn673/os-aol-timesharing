#include "procmgr.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t stop_signal = 0;

/* Simpan sinyal pertama untuk ditangani alur utama, tanpa syscall. */
static void request_stop(int signum)
{
    if (stop_signal == 0) {
        stop_signal = signum;
    }
}

/* Pasang handler SIGINT dan SIGTERM dengan sigaction, lalu buka blokirnya. */
static int setup_handlers(void)
{
    struct sigaction action = {0};

    action.sa_handler = request_stop;
    if (sigemptyset(&action.sa_mask) == -1 ||
        sigaddset(&action.sa_mask, SIGINT) == -1 ||
        sigaddset(&action.sa_mask, SIGTERM) == -1 ||
        sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1) {
        return -1;
    }

    return sigprocmask(SIG_UNBLOCK, &action.sa_mask, NULL);
}

/* Buat child melalui pm_spawn dan cetak PID untuk pemeriksaan ps. */
static int spawn_for_test(pcb_t *p, int id, const char *name, int work_total)
{
    if (pm_spawn(p, id, name, work_total) == -1) {
        perror("pm_spawn");
        return -1;
    }

    printf("child PID=%ld (%s)\n", (long)p->pid, p->name);
    if (p->state != PROC_READY) {
        fputs("GAGAL: child baru harus berstatus READY.\n", stderr);
        return -1;
    }
    return 0;
}

/* Beri A satu giliran dengan sleep, hentikan A, lalu lanjutkan B. */
static int exercise(pcb_t procs[2], int wait_for_signal)
{
    if (spawn_for_test(&procs[0], 0, "A", 30) == -1) {
        return -1;
    }
    if (stop_signal != 0) {
        return 0;
    }
    if (spawn_for_test(&procs[1], 1, "B", wait_for_signal ? 30 : 1) == -1) {
        return -1;
    }
    if (stop_signal != 0) {
        return 0;
    }

    puts("Giliran A.");
    if (pm_resume(&procs[0]) == -1) {
        perror("pm_resume A");
        return -1;
    }

    if (procs[0].state != PROC_RUNNING) {
        fputs("GAGAL: A harus berstatus RUNNING.\n", stderr);
        return -1;
    }

    if (stop_signal == 0) {
        (void)sleep(2);
    }
    if (stop_signal != 0) {
        return 0;
    }

    if (pm_pause(&procs[0]) == -1) {
        perror("pm_pause A");
        return -1;
    }
    if (procs[0].state != PROC_STOPPED) {
        fputs("GAGAL: A harus berstatus STOPPED.\n", stderr);
        return -1;
    }
    puts("A dihentikan. Giliran B.");
    if (pm_resume(&procs[1]) == -1) {
        perror("pm_resume B");
        return -1;
    }

    if (wait_for_signal) {
        puts("Siap menerima SIGINT atau SIGTERM.");
    }

    int remaining = 10;
    while (stop_signal == 0) {
        int result = pm_reap(&procs[1]);

        if (result == -1) {
            perror("pm_reap B");
            return -1;
        }
        if (!wait_for_signal) {
            if (result == 1) {
                if (procs[1].state != PROC_FINISHED || procs[1].pid != 0) {
                    fputs("GAGAL: B harus berstatus FINISHED dengan PID 0.\n", stderr);
                    return -1;
                }
                puts("B selesai sendiri dan dipungut.");
                return 0;
            }
            if (remaining == 0) {
                fputs("GAGAL: B belum selesai setelah 10 detik.\n", stderr);
                return -1;
            }
            --remaining;
        }
        (void)sleep(1);
    }

    return 0;
}

/* Panggil cleanup modul dan periksa dengan waitpid bahwa child sudah habis. */
static int verify_cleanup(pcb_t procs[2])
{
    pm_cleanup_all(procs, 2);

    pid_t result;
    do {
        result = waitpid(-1, NULL, WNOHANG);
    } while (result == -1 && errno == EINTR);

    if (result != -1 || errno != ECHILD ||
        procs[0].pid != 0 || procs[1].pid != 0) {
        fputs("GAGAL: masih ada child atau status cleanup tidak valid.\n", stderr);
        return -1;
    }

    puts("OK: waitpid mengembalikan ECHILD.");
    return 0;
}

/* Jalankan uji dan lakukan cleanup di luar handler sinyal. */
int main(int argc, char *argv[])
{
    pcb_t procs[2] = {0};
    const int wait_for_signal = argc == 2 &&
        strcmp(argv[1], "--wait-for-interrupt") == 0;

    if (argc != 1 && !wait_for_signal) {
        fputs("Penggunaan: test_procmgr [--wait-for-interrupt]\n", stderr);
        return 1;
    }
    if (setvbuf(stdout, NULL, _IONBF, 0) != 0) {
        fputs("Gagal mengatur buffer stdout.\n", stderr);
        return 1;
    }
    if (setup_handlers() == -1) {
        perror("setup_handlers");
        return 1;
    }

    int result = exercise(procs, wait_for_signal);

    if (stop_signal != 0) {
        const char *name = stop_signal == SIGINT ? "SIGINT" : "SIGTERM";
        printf("%s diterima. Membersihkan child.\n", name);
    }
    if (verify_cleanup(procs) == -1) {
        return 1;
    }
    if (stop_signal != 0) {
        return 128 + stop_signal;
    }
    if (result == -1) {
        fputs("GAGAL: uji pengelolaan proses.\n", stderr);
        return 1;
    }

    puts("OK: uji pengelolaan proses.");
    return 0;
}
