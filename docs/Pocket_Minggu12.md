# Handoff pocket Minggu 12

`Table::getPockets()` mempertahankan ID 0–5: kiri, tengah, kanan di sisi atas, lalu urutan yang sama di sisi bawah. `mouthA`, `mouthB`, dan `outward` mendefinisikan bukaan. `centerPosition` kini berada di dalam rongga; `captureRadius` dipertahankan untuk kompatibilitas, bukan lagi pemicu bola masuk. `Table::getCushions()` memberi segmen rail dan jaw yang sama untuk fisika dan gambar. Area meja dan radius bola 15 px tidak berubah.

`PhysicsEngine` menandai bola masuk setelah pusat bola melewati garis mulut dengan ruang yang cukup di antara jaw. `ShotResult` tetap berisi nomor object ball tanpa duplikasi, `cueBallPocketed` untuk scratch, kontak pertama, dan fakta cushion. Pantulan jaw termasuk kontak cushion. `getLastShotResult()` tetap memberi hasil pukulan yang selesai. Evaluasi aturan tidak membaca animasi.

`MatchSession::takePocketEntries()` menguras antrean visual: nomor bola, ID pocket, posisi tangkap dan arah terakhir. `ScreenManager` menggunakan event ini untuk animasi 0,20 detik. Bibir dan jaw digambar di depan bola yang sedang masuk. Menguras antrean tidak mengubah `ShotResult`, dan animasi tidak menghalangi selesainya simulasi. Respons scratch Minggu 11 tetap berlaku sampai Argo menggantinya dengan alur aturan. Satya dapat memakai titik tengah mulut untuk bidikan ke pocket; pusat rongga tidak lagi sama dengan titik bukaan.

## Uji regresi

Dari root repo, dengan `g++` UCRT64 dan `SFML_ROOT` mengarah ke SDK SFML 2.4.2 UCRT64:

```bash
mkdir -p build
g++ -O2 -std=c++14 -Iinclude -I"$SFML_ROOT/include" tests/pocket_tests.cpp src/{PhysicsEngine,Table,Ball}.cpp -o build/pocket_tests.exe
./build/pocket_tests.exe
```

`tests/pocket_native.cpp` memakai renderer dan sesi asli di window 1280 x 720. Kompilasi dengan seluruh `src/*.cpp` kecuali `main.cpp`, serta link `sfml-graphics`, `sfml-window`, dan `sfml-system`. Jalankan dari root repo dengan DLL pada PATH atau di samping executable uji, dan siapkan `build/evidence/` untuk hasil tangkapan.
