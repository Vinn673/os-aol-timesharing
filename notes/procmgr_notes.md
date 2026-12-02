# Catatan video Anggota 2 — Process Management dan Signals

## Dari `fork()` sampai proses siap

`pcb_t` menyimpan ID, nama, PID, status, dan jumlah langkah kerja. Parent memanggil `pm_spawn()`, yang menjalankan `fork()`. Parent menerima PID child. Child menerima nilai 0 dari `fork()`, menyiapkan sinyalnya, lalu menghentikan dirinya sendiri dengan `raise(SIGSTOP)` sebelum masuk ke loop kerja.

Parent memakai `waitpid(pid, &status, WUNTRACED)` dan memeriksa `WIFSTOPPED(status)`. Penghentian ini perlu dikonfirmasi karena parent dan child bisa dijadwalkan dalam urutan berbeda setelah `fork()`. Parent baru mencatat `PROC_READY` setelah child benar-benar berhenti.

Jika `fork()` gagal, `pm_spawn()` mengembalikan `-1` dengan `errno` dari `fork()`. Percobaan itu belum membuat child. Driver meneruskan kegagalan ke alur utama, yang memanggil `pm_cleanup_all()` untuk semua PCB, termasuk PCB yang sebelumnya sudah berhasil dibuat.

## Dari `SIGCONT` sampai pergantian giliran

- `pm_resume()` memakai `kill(pid, SIGCONT)` untuk melanjutkan child, lalu mencatat `PROC_RUNNING`.
- Child menunggu sekitar satu detik per langkah dan mencetak `[A pid=1234] working... (1/30)`. Setelah langkah terakhir, child keluar dengan status 0 melalui `_exit(0)`. Fungsi ini menghindari pemrosesan ulang buffer dan handler keluar yang diwarisi dari parent.
- `pm_pause()` mengirim `SIGSTOP` dan menunggu konfirmasi lewat `waitpid(..., WUNTRACED)` sebelum mencatat `PROC_STOPPED`. Driver memakai `sleep(2)` di parent, lalu menghentikan A sebelum melanjutkan B.

`work_total` menentukan jumlah langkah yang dilakukan child. `work_done` dikelola parent karena parent dan child mempunyai ruang alamat masing-masing setelah `fork()`. Jeda sekitar satu detik memakai waktu nyata, sehingga langkah kerja ini tidak mengukur pemakaian CPU.

## Dari terminasi sampai `waitpid()`

- `pm_reap()` memakai `waitpid(..., WNOHANG)` untuk memeriksa status keluar tanpa menunggu. Hasilnya `1` jika child sudah selesai, `0` jika masih hidup, dan `-1` jika ada kesalahan. Saat mengecek apakah child selesai, bandingkan hasil dengan `1`.
- `pm_terminate()` mengirim `SIGTERM` lalu `SIGCONT`. Sinyal kedua memastikan child yang berhenti bisa memproses terminasi. Parent kemudian memanggil `waitpid()` untuk mengambil status keluar. Child yang sudah keluar bisa tetap tercatat sebagai zombie sampai status itu diambil.
- `waitpid()` diulang jika mengembalikan `EINTR`. Jika `kill()` mengembalikan `ESRCH`, modul memeriksa status secara aman dengan `waitpid()`. Untuk child yang sudah dipungut, modul mencatat `PROC_FINISHED` dan mengosongkan PID menjadi 0.

## Demo dan integrasi

Saat **Ctrl+C** atau **SIGTERM**, handler parent hanya mencatat sinyal pada variabel `volatile sig_atomic_t`. Alur utama berhenti memberi giliran dan memanggil `pm_cleanup_all()`. Child mengabaikan SIGINT dan memakai perilaku bawaan SIGTERM agar parent bisa mengatur pembersihan.

Pada demo normal, tunjukkan A bekerja, A berhenti, lalu B bekerja dan selesai sendiri. Saat demo sinyal, jalankan driver dengan `--wait-for-interrupt` dan tekan Ctrl+C setelah pesan siap muncul. Di kedua demo, `waitpid(-1, ..., WNOHANG)` di akhir harus mengembalikan `-1` dengan `errno == ECHILD`. Pengecekan dengan `ps` memakai PID awal yang dicetak driver.

Untuk integrasi, pasang handler sebelum memanggil `pm_spawn()`, simpan satu PCB per child, dan panggil `pm_cleanup_all()` dari alur utama baik saat selesai maupun saat ada kesalahan atau sinyal penghentian. Serahkan `waitpid()` atas child modul kepada `procmgr` dan pertahankan perilaku bawaan `SIGCHLD` agar status keluar tersedia.
