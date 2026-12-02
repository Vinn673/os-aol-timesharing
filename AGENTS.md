# Proyek: Simulasi Time-Sharing (COMP6697001 Operating Systems, AOL)

Baca `docs/brief.md` sebelum mengerjakan apa pun.

## Konteks
- Tugas kelompok 4 orang. Pemilik folder ini adalah **Anggota 2 (Process Management dan Signals)**.
- Anggota 3 mengerjakan timer (SIGALRM) dan scheduler Round Robin, lalu menggabungkan modul Anggota 2.
- Kode ini akan dijelaskan oleh mahasiswa di video 5-10 menit, jadi harus sederhana dan mudah dijelaskan.

## Aturan teknis
- Bahasa C (C11), target Linux/Ubuntu.
- Compile dengan: `gcc -Wall -Wextra -Wpedantic -std=c11 -D_POSIX_C_SOURCE=200809L`
- Hanya library standar C dan POSIX. Tanpa dependensi eksternal.
- Kode harus compile tanpa warning.
- Setiap kegagalan `fork`, `kill`, `waitpid` harus dicek dan ditangani (cek `errno`; `ESRCH` berarti proses sudah tiada).
- Tidak boleh ada child zombie atau child yang tertinggal setelah program selesai atau saat Ctrl+C.
- Komentar singkat di tiap fungsi: tujuan dan syscall yang dipakai. Gunakan satu bahasa secara konsisten.

## Batasan scope
- Jangan mengimplementasikan timer, `SIGALRM`, atau Round Robin (itu bagian Anggota 3).
- Jangan mengubah kernel atau menambah system call. Belum dikonfirmasi dosen.
- Jangan mengubah interface di `src/procmgr.h` tanpa memberi tahu pemilik folder, karena Anggota 3 bergantung padanya.
- Jangan mengubah `scheduler.c` / `main.c` jika ada (milik Anggota 3).

## Struktur folder
```
src/     kode C (procmgr.h, procmgr.c, test_procmgr.c)
notes/   catatan cara kerja untuk video
build/   hasil compile
docs/    brief tugas
Makefile target: all, test, clean
```

## Cara bekerja
1. Jelaskan rencana singkat sebelum menulis kode.
2. Tulis kode, compile, jalankan test.
3. Tunjukkan output dan bukti tidak ada proses tertinggal (`ps`).
4. Rangkum: apa yang dibuat, cara compile/run, dan bagian yang perlu dipahami untuk video.
