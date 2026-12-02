# Brief Tugas: AOL Operating Systems (COMP6697001)

Semester 1, 2026/2027 | BINUS University | AOL Case Study - Practical Works | Kelompok 4 orang

## 1. Gambaran tugas
Membuat **simulasi time-sharing system** dalam bahasa **C** pada Linux/UNIX, menggunakan **signals dan timers** untuk mengatur beberapa proses secara bergantian.

Output akhir: source code, executable, dan video demonstrasi 5-10 menit (demo program + penjelasan cara kerja kode). Dikumpulkan dalam ZIP ke Binusmaya (atau link OneDrive universitas jika terlalu besar).

## 2. Rancangan teknis yang disarankan (usulan kelompok, bukan ketentuan dosen)
Contoh: A -> B -> C -> A, time quantum 2 detik.

| Komponen | Fungsi |
|---|---|
| `fork()`, `waitpid()` | Membuat dan mengelola child process |
| `kill()`, `SIGSTOP`, `SIGCONT` | Mengirim signal, menghentikan dan melanjutkan proses |
| `SIGALRM`, `alarm()` / `setitimer()` | Memicu pergantian giliran berdasarkan timer |
| Round Robin | Menentukan urutan giliran proses |

Alur simulasi:
- Buat beberapa child process dan atur time quantum masing-masing.
- Timer menentukan kapan giliran proses berakhir; signal dipakai untuk menghentikan dan melanjutkan proses.
- Terminal menampilkan urutan proses dan pergantian giliran.
- Semua proses dihentikan dan dibersihkan saat simulasi selesai.

## 3. Pembagian jobdesk
- **Anggota 1** - Setup Linux (Ubuntu/VirtualBox), install GCC, uji compiler, dokumentasi instalasi.
- **Anggota 2** - Process management dan signals (**ini bagian saya**, detail di bawah).
- **Anggota 3** - Timer, SIGALRM, Round Robin, integrasi kode, executable final.
- **Anggota 4** - Video, dokumentasi, ZIP pengumpulan.

### Jobdesk Anggota 2 (bagian saya)
- Buat struktur program C dan child process dengan `fork()`; simpan PID tiap proses.
- Implementasikan penghentian dan pelanjutan proses dengan `SIGSTOP` dan `SIGCONT`; tangani kegagalan pembuatan proses.
- Atur terminasi dan pembersihan child process; koordinasikan interface kode dengan Anggota 3.
- Jelaskan bagian ini di video.

Hasil yang diharapkan: modul process management dan signals, catatan cara kerja, rekaman penjelasan.

## 4. Interface modul (usulan, disepakati dengan Anggota 3)
```c
typedef enum { PROC_READY, PROC_RUNNING, PROC_STOPPED, PROC_FINISHED } proc_state_t;

typedef struct {
    int id;              // 0..n-1
    char name[8];        // "A", "B", "C", ...
    pid_t pid;
    proc_state_t state;
    int work_total;      // total detik kerja yang harus diselesaikan child
    int work_done;       // dilacak di parent
} pcb_t;

int  pm_spawn(pcb_t *p, int id, const char *name, int work_total); // fork; child langsung raise(SIGSTOP) sampai di-SIGCONT
int  pm_resume(pcb_t *p);      // kill(pid, SIGCONT); state = RUNNING
int  pm_pause(pcb_t *p);       // kill(pid, SIGSTOP); state = STOPPED/READY
int  pm_terminate(pcb_t *p);   // SIGTERM lalu waitpid; state = FINISHED
int  pm_reap(pcb_t *p);        // waitpid(WNOHANG); true jika child sudah selesai sendiri
void pm_cleanup_all(pcb_t *procs, int n);
```

Perilaku child: loop yang tiap 1 detik mencetak `[A pid=1234] working... (k/N)` sampai selesai, lalu `exit(0)`.

## 5. Build dan pengujian
- Compile: `gcc -Wall -Wextra timesharing.c -o timesharing` (nama file menyesuaikan implementasi).
- Run: `./timesharing`. Periksa urutan proses sesuai rancangan dan pergantian terjadi saat quantum habis.
- Uji beberapa konfigurasi, periksa error, dan pastikan tidak ada child process tertinggal setelah selesai (cek dengan `ps`).

## 6. Penilaian
| Kriteria | Bobot |
|---|---|
| Kemampuan instalasi operating system | 30% |
| Kemampuan membuat program C | 40% |
| Kemampuan menjelaskan program | 30% |

Semua anggota harus memahami keseluruhan program, bukan hanya bagiannya sendiri.

## 7. Hal yang belum pasti (jangan diasumsikan oleh AI)
- Rubrik menyebut *modified system call* dan integrasi kernel, tetapi instruksi utama hanya meminta signals dan timers. **Belum dikonfirmasi dosen, jadi jangan menyentuh kernel.**
- Aturan penggunaan AI belum diisi di form. Penggunaan AI harus dideklarasikan jujur.
