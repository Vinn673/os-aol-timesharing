# Simulasi Time-Sharing — Process Management

Proyek AOL **COMP6697001 Operating Systems** di BINUS University. Modul Anggota 2 mengelola child process di Linux dengan `fork()`, `kill()`, dan `waitpid()`. Driver mandiri mendemonstrasikan pergantian A ke B dengan `sleep(2)`. Timer `SIGALRM` dan scheduler Round Robin dikerjakan oleh Anggota 3 saat integrasi.

## Persyaratan

- Linux atau Ubuntu, termasuk Ubuntu di WSL.
- GCC dengan dukungan C11, GNU Make, dan `ps` untuk pemeriksaan proses.
- Makefile memakai `-Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L`.

## Build dan uji normal

Jalankan dari root proyek di terminal Ubuntu.

```bash
make all && make test > build/uji-normal.log && cat build/uji-normal.log
```

`make all` membuat `build/test_procmgr`, `make test` menjalankan driver, dan `make clean` menghapus executable hasil build.

Keluaran uji akan menyerupai contoh berikut. PID yang tampil berasal dari sistem.

```text
./build/test_procmgr
child PID=1234 (A)
child PID=1235 (B)
Giliran A.
[A pid=1234] working... (1/30)
A dihentikan. Giliran B.
[B pid=1235] working... (1/1)
B selesai sendiri dan dipungut.
OK: waitpid mengembalikan ECHILD.
OK: uji pengelolaan proses.
```

Jumlah baris kerja A bisa berbeda sesuai penjadwalan. `ECHILD` menunjukkan bahwa parent sudah tidak memiliki child. Periksa PID yang dicetak dengan `ps`.

```bash
pids=$(awk -F'[= ]+' '/^child PID=/{print $3}' build/uji-normal.log | paste -sd, -)
test -n "$pids" && ps -o pid=,ppid=,stat=,comm= -p "$pids"
```

`ps` diharapkan tidak mencetak baris proses.

## Uji cleanup dengan Ctrl+C

```bash
./build/test_procmgr --wait-for-interrupt
```

Tunggu pesan `Siap menerima SIGINT atau SIGTERM.` lalu tekan **Ctrl+C**. Driver diharapkan mencetak `SIGINT diterima. Membersihkan child.` dan `OK: waitpid mengembalikan ECHILD.` Periksa status keluar dengan `echo $?` segera setelah driver berhenti. SIGINT menghasilkan `130`, sedangkan SIGTERM yang dikirim ke parent menghasilkan `143`.

## Integrasi modul

1. Sertakan `procmgr.h` dan ikut kompilasi `src/procmgr.c`. Siapkan satu `pcb_t` per child dan pasang handler penghentian di parent sebelum membuat child.
2. `pm_spawn()` membuat child dan menunggu sampai child berhenti pada `SIGSTOP`. `pm_resume()` melanjutkannya dengan `SIGCONT`, dan `pm_pause()` mengonfirmasi bahwa child sudah berhenti.
3. `pm_reap()` mengembalikan `1` saat child selesai, `0` saat masih hidup, dan `-1` saat terjadi kesalahan. Pemanggil mengelola `work_done`. Serahkan `waitpid()` untuk child modul kepada `procmgr`.
4. Panggil `pm_cleanup_all()` dari alur utama saat selesai, terjadi kegagalan, atau diterima sinyal penghentian. Modul mengirim `SIGTERM`, membangunkan child yang berhenti dengan `SIGCONT`, dan mengambil status keluarnya dengan `waitpid()`.

## Berkas proyek

- [Interface modul](src/procmgr.h) dan [implementasi](src/procmgr.c)
- [Driver uji mandiri](src/test_procmgr.c) dan [Makefile](Makefile)
- [Catatan demo video](notes/procmgr_notes.md) dan [brief tugas](docs/brief.md)
