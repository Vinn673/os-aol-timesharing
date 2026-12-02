#include "procmgr.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Catat bahwa child sudah dipungut, tanpa syscall. */
static void mark_finished(pcb_t *p)
{
    p->pid = 0;
    p->state = PROC_FINISHED;
}

/* Ambil status child dengan waitpid dan ulangi jika terinterupsi sinyal. */
static pid_t wait_child(pid_t pid, int *status, int options)
{
    pid_t result;

    do {
        result = waitpid(pid, status, options);
    } while (result == -1 && errno == EINTR);

    return result;
}

/* Pungut child yang berakhir dengan waitpid blocking. */
static int wait_finished(pcb_t *p)
{
    if (wait_child(p->pid, NULL, 0) == -1 &&
        errno != ECHILD && errno != ESRCH) {
        return -1;
    }

    mark_finished(p);
    return 0;
}

/* Tunggu konfirmasi STOP atau status keluar dari waitpid. */
static int wait_stopped(pcb_t *p, proc_state_t stopped_state)
{
    int status;

    if (wait_child(p->pid, &status, WUNTRACED) == -1) {
        if (errno == ECHILD || errno == ESRCH) {
            mark_finished(p);
            errno = ESRCH;
        }
        return -1;
    }

    if (!WIFSTOPPED(status)) {
        mark_finished(p);
        errno = ESRCH;
        return -1;
    }

    p->state = stopped_state;
    return 0;
}

/* Atur sinyal dengan sigaction, berhenti dengan raise, lalu bekerja dengan nanosleep. */
static _Noreturn void run_child(const pcb_t *p)
{
    struct sigaction action = {0};
    sigset_t term_mask;

    action.sa_handler = SIG_DFL;
    if (sigemptyset(&action.sa_mask) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1) {
        _exit(1);
    }

    action.sa_handler = SIG_IGN;
    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigemptyset(&term_mask) == -1 ||
        sigaddset(&term_mask, SIGTERM) == -1 ||
        sigprocmask(SIG_UNBLOCK, &term_mask, NULL) == -1 ||
        raise(SIGSTOP) != 0) {
        _exit(1);
    }

    for (int i = 0; i < p->work_total; ++i) {
        struct timespec remaining = { .tv_sec = 1, .tv_nsec = 0 };

        while (nanosleep(&remaining, &remaining) == -1) {
            if (errno != EINTR) {
                _exit(1);
            }
        }

        if (dprintf(STDOUT_FILENO, "[%s pid=%ld] working... (%d/%d)\n",
                    p->name, (long)getpid(), i + 1, p->work_total) < 0) {
            _exit(1);
        }
    }

    _exit(0);
}

/* Buat child dengan fork dan konfirmasi penghentian awal dengan waitpid. */
int pm_spawn(pcb_t *p, int id, const char *name, int work_total)
{
    if (p == NULL || name == NULL || work_total <= 0) {
        errno = EINVAL;
        return -1;
    }

    p->id = id;
    size_t name_length = strnlen(name, sizeof p->name - 1);
    memmove(p->name, name, name_length);
    p->name[name_length] = '\0';
    p->work_total = work_total;
    p->work_done = 0;
    mark_finished(p);

    pid_t pid = fork();
    if (pid == -1) {
        return -1;
    }
    if (pid == 0) {
        run_child(p);
    }

    p->pid = pid;
    if (wait_stopped(p, PROC_READY) == -1) {
        int saved_errno = errno;

        if (p->pid > 0 && pm_terminate(p) == -1) {
            return -1;
        }
        errno = saved_errno;
        return -1;
    }

    return 0;
}

/* Lanjutkan child dengan kill(SIGCONT). */
int pm_resume(pcb_t *p)
{
    int result = pm_reap(p);

    if (result != 0) {
        if (result == 1) {
            errno = ESRCH;
        }
        return -1;
    }

    if (kill(p->pid, SIGCONT) == -1) {
        if (errno == ESRCH && wait_finished(p) == 0) {
            errno = ESRCH;
        }
        return -1;
    }

    p->state = PROC_RUNNING;
    return 0;
}

/* Hentikan child dengan kill(SIGSTOP) dan konfirmasi lewat waitpid. */
int pm_pause(pcb_t *p)
{
    int result = pm_reap(p);

    if (result != 0) {
        if (result == 1) {
            errno = ESRCH;
        }
        return -1;
    }
    if (p->state == PROC_READY || p->state == PROC_STOPPED) {
        p->state = PROC_STOPPED;
        return 0;
    }

    if (kill(p->pid, SIGSTOP) == -1) {
        if (errno == ESRCH && wait_finished(p) == 0) {
            errno = ESRCH;
        }
        return -1;
    }

    return wait_stopped(p, PROC_STOPPED);
}

/* Kirim SIGTERM, bangunkan child jika berhenti, lalu pungut dengan waitpid. */
int pm_terminate(pcb_t *p)
{
    int result = pm_reap(p);

    if (result != 0) {
        return result == 1 ? 0 : -1;
    }

    if (kill(p->pid, SIGTERM) == -1) {
        if (errno == ESRCH) {
            return wait_finished(p);
        }
        return -1;
    }

    if (kill(p->pid, SIGCONT) == -1 && errno != ESRCH) {
        return -1;
    }

    return wait_finished(p);
}

/* Cek dan pungut child yang sudah keluar dengan waitpid(WNOHANG). */
int pm_reap(pcb_t *p)
{
    if (p == NULL || p->pid < 0) {
        errno = EINVAL;
        return -1;
    }
    if (p->pid == 0) {
        return 1;
    }

    pid_t result = wait_child(p->pid, NULL, WNOHANG);
    if (result == 0) {
        return 0;
    }
    if (result == -1 && errno != ECHILD && errno != ESRCH) {
        return -1;
    }

    mark_finished(p);
    return 1;
}

/* Terminasi dan pungut setiap child melalui pm_terminate. */
void pm_cleanup_all(pcb_t *procs, int n)
{
    for (int i = 0; i < n; ++i) {
        if (pm_terminate(&procs[i]) == -1) {
            perror("pm_terminate");
        }
    }
}
