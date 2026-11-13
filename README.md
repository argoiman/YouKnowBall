# YouKnowBall

## Tentang Proyek

YouKnowBall adalah proyek game biliar 2D untuk desktop menggunakan C++ dan SFML 2.4.2. Proyek Kelompok 9 ini dikembangkan untuk mata kuliah Desain dan Pemrograman Berorientasi Objek, dengan target mode 8-Ball dan 9-Ball.

## Status Pengembangan

Tahap 1 mencakup meja biliar, enam pocket, bola bernomor, susunan awal 8-Ball dan 9-Ball, visual stik biliar, serta window dan rendering SFML. Game belum dapat dimainkan sepenuhnya. Bola belum bergerak dan pukulan belum dapat dieksekusi.

Radius visual dan fisika bola adalah 15 piksel, dengan diameter 30 piksel pada tampilan logis 1280 × 720. Gunakan data bersama di `TableGeometry.hpp` dan radius setiap `Ball` untuk melanjutkan fisika. Jangan menggandakan konstanta geometri atau mengubah kontrak class tanpa kesepakatan kelompok.

## Teknologi

- C++14.
- SFML 2.4.2.
- GCC 15.2.0 dari MSYS2 UCRT64 pada Windows x64.
- Script build Python 3, tanpa paket tambahan untuk build aplikasi.

## Cara Build

Diperlukan MSYS2 UCRT64 dengan GCC dan SDK SFML 2.4.2 yang dibangun untuk toolchain UCRT64 yang sama. SDK berisi folder `include`, `lib`, dan `bin`. Binary SFML lama untuk MinGW/MSVCRT tidak kompatibel dengan konfigurasi ini. SDK dan compiler tidak disertakan dalam paket source.

Konfigurasi berikut diuji pada Windows. Jalankan dari folder source melalui PowerShell, lalu ganti lokasi SDK sesuai instalasi:

```powershell
$env:CXX = "C:/msys64/ucrt64/bin/g++.exe"
$env:SFML_ROOT = "C:/SDK/SFML-2.4.2-ucrt64"
python build.py
```

Hasilnya berada di `build/YouKnowBall.exe`. Script menyalin aset dan DLL yang diperlukan ke folder build. Build aplikasi menggunakan PNG yang tersedia, jadi tidak perlu menjalankan generator aset.

Untuk mereproduksi sprite, pasang Pillow pada Python, lalu jalankan `python tools/generate_ball_sprites.py`. Nomor bola sudah menyatu dalam sprite, bukan teks yang digambar terpisah.

## Cara Menjalankan

Dari hasil build, buka folder `build` lalu jalankan `YouKnowBall.exe`. Pada paket penyerahan, jalankan `playable/YouKnowBall.exe` dari folder `playable`. Pertahankan DLL, folder `assets`, dan lisensi yang menyertainya. Paket playable tidak memerlukan compiler atau SDK SFML.

Aset dibaca relatif terhadap working directory. Jika menjalankan melalui terminal, pindah dahulu ke folder executable:

```powershell
cd playable
.\YouKnowBall.exe
```

## Kontrol Demo

- `8`: menampilkan susunan awal 8-Ball.
- `9`: menampilkan susunan awal 9-Ball.

Tombol ini dipakai selama pengembangan, bukan mekanisme pemilihan mode final. Window dapat di-resize dan ditutup melalui tombol tutup window.

## Pengembangan Berikutnya

Tahap berikutnya mencakup pergerakan bola, gesekan, tumbukan, pantulan cushion, deteksi pocket, serta input dan eksekusi pukulan. Satya melanjutkan `PhysicsEngine`, `HumanController`, pengaturan arah dan power, serta `ShotCommand`.

Beberapa method baseline masih berupa deklarasi tanpa definisi, antara lain `Ball::applyImpulse`, `Ball::updatePosition`, `Cue::calculateImpulse`, dan `Cue::predictTrajectory`. Method tersebut belum dipanggil aplikasi Tahap 1.

## Anggota Kelompok

- Rapid Akbar Sinatria.
- Muhammad Argo Iman.
- Satya Firma Ashari.

## Aset dan Lisensi

Sprite bola dibuat secara programatis melalui generator dalam repository. Font Source Sans 3 menggunakan SIL Open Font License, tersedia di `assets/fonts/LICENSE.txt`. Lisensi library runtime disertakan di folder `licenses` pada paket penyerahan. Atribusi dan catatan distribusi tersedia di `licenses/NOTICE.txt`.
