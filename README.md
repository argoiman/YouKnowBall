# YouKnowBall

![Language](https://img.shields.io/badge/Language-C%2B%2B17-00599C?style=flat&logo=cplusplus&logoColor=white)
![Framework](https://img.shields.io/badge/Library-SFML%202.4.2-8CC445?style=flat&logo=sfml&logoColor=white)
![Compiler](https://img.shields.io/badge/Compiler-MinGW--w64%20(GCC)-4EAA25?style=flat&logo=gnu&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=flat&logo=windows&logoColor=white)
![Build](https://img.shields.io/badge/Release-Playable%20Ready%20(.exe)-2EA44F?style=flat)
![Game Mode](https://img.shields.io/badge/Game%20Mode-8%20%26%209%20Ball%20Pool%20(PvP%20%26%20AI)-1F6FEB?style=flat)
![Course](https://img.shields.io/badge/Course-DPBO%20Ilmu%20Komputer%20UNJ-6F42C1?style=flat)

**YouKnowBall** adalah permainan simulasi biliar **8-Ball** dan **9-Ball** 2D sudut pandang *top-down* berbasis **C++17** dan **SFML 2.4.2**. Proyek ini dikembangkan sebagai Tugas Akhir Mata Kuliah **Desain dan Pemrograman Berorientasi Objek (DPBO)** pada Program Studi Ilmu Komputer, Universitas Negeri Jakarta (UNJ).

Aplikasi ini dibangun dengan arsitektur modular yang memisahkan mesin simulasi fisika tumbukan (`PhysicsEngine`), evaluasi aturan permainan 8-Ball dan 9-Ball (`GameRules`), manajemen siklus pertandingan berbasis *8-phase state machine* (`MatchSession`), antarmuka pengguna (`ScreenManager`), sistem audio (`AudioManager`), serta penyimpanan riwayat lokal (`StorageManager`).

---

## Daftar Isi

- [Anggota Kelompok 9](#anggota-kelompok-9)
- [Fitur Utama](#fitur-utama)
- [Cara Menjalankan Aplikasi](#cara-menjalankan-aplikasi)
- [Kontrol & Mekanisme Permainan](#kontrol--mekanisme-permainan)
- [Arsitektur Kode & Penerapan OOP](#arsitektur-kode--penerapan-oop)
- [Struktur Direktori](#struktur-direktori)
- [Lisensi & Atribusi Aset](#lisensi--atribusi-aset)

---

## Anggota Kelompok 9

| No | Nama Lengkap | NIM | GitHub | Tanggung Jawab Modul |
| :--- | :--- | :--- | :--- | :--- |
| 1 | **Satya Firma Ashari** | `1313625041` | [@Satya-F](https://github.com/Satya-F) | Mesin Fisika 2D (`PhysicsEngine`), Mekanika Tongkat & Prediksi Lintasan (`Cue`), Geometri Meja (`TableGeometry`), serta AI (`BotController`) |
| 2 | **Rapid Akbar Sinatria** | `1313625050` | [@LzRoars](https://github.com/LzRoars) | Antarmuka Pengguna (`ScreenManager` untuk seluruh layar & HUD), Manajemen Window (*Windowed* & *Fullscreen*), serta `AudioManager` |
| 3 | **Muhamad Argo Iman** | `1313625055` | [@argoiman](https://github.com/argoiman) | Arsitektur Inti, `GameRules` (8-Ball & 9-Ball), `MatchSession` (*8-Phase State Machine*), `StorageManager`, Antarmuka `PlayerController`, & Integrasi Sistem |

---

## Fitur Utama

- **Dua Varian Aturan Biliar Resmi (8-Ball & 9-Ball):**
  - **Mode 8-Ball:** Mendukung fase meja terbuka (*open table*), pembagian kelompok bola *solids* (1-7) dan *stripes* (9-15), deteksi seluruh pelanggaran (*foul*), bola putih masuk lubang (*scratch*), penempatan bebas (*ball-in-hand*), pengembalian bola (*respot*), serta validasi kemenangan dan kekalahan bola 8.
  - **Mode 9-Ball:** Menggunakan bola 1 hingga 9 dengan aturan wajib menyentuh bola bernomor terkecil di meja terlebih dahulu (*lowest-numbered ball first*), pemberian *ball-in-hand* saat terjadi pelanggaran (*foul*), serta penentuan pemenang saat bola 9 masuk secara sah.
- **Mode Lawan Fleksibel (PvP & PvAI):** Mendukung **Player vs Player (Local 2-Player)** dan **Player vs AI (`BotController`)** dengan kalkulasi sudut, target bola sah, dan kekuatan tembakan otomatis oleh bot untuk mode 8-Ball maupun 9-Ball.
- **Sistem Fisika, Prediksi Lintasan & Batal Tembakan:** Simulasi tumbukan antar-bola dan pantulan dinding meja (*cushion*) berbasis vektor 2D lengkap dengan garis prediksi lintasan (*trajectory guide*), pengatur kekuatan pukulan (*power gauge*), serta fitur pembatalan tembakan (**`Space`**) untuk mereset daya dan membidik ulang.
- **Audio Dinamis Multi-Layer:** Musik latar terpisah untuk menu utama dan pertandingan, disertai 23 efek suara (*SFX*) yang menyesuaikan intensitas tumbukan (*soft* dan *normal*) serta suara bola menggelinding di atas kain meja (*felt*).
- **8 Layar Antarmuka & Mode Tampilan:** Mencakup *Main Menu*, *Match Setup* (pilihan mode 8-Ball/9-Ball & PvP/AI), *Game Screen*, *Pause Menu*, *App Settings*, *How to Play*, *Results Screen*, dan *Match History*, serta mendukung peralihan mode *Windowed* dan *Fullscreen*.
- **Persistensi Data Portabel:** Menyimpan pengaturan aplikasi dan catatan riwayat pertandingan (*Match History*) beserta mode permainannya secara otomatis ke berkas lokal tanpa memerlukan database eksternal.

---

## Cara Menjalankan Aplikasi

### Opsi 1: Langsung Bermain (Tanpa Compile - Direkomendasikan)

Repositori ini sudah menyertakan paket rilis siap pakai di dalam folder `playable/` yang memuat file eksekusi beserta seluruh pustaka runtime (`.dll`), aset, dan lisensi yang dibutuhkan:

1. Unduh repositori ini (*Code > Download ZIP*) atau lakukan `git clone`:
   ```bash
   git clone https://github.com/argoiman/YouKnowBall.git
   cd YouKnowBall/playable
   ```
2. Jalankan **`YouKnowBall.exe`** secara langsung (klik dua kali atau melalui terminal).

### Opsi 2: Kompilasi Manual dari Source Code

**Prasyarat:**
- Compiler C++ dengan dukungan standar **C++17** (MinGW-w64 `g++` 8.1+ atau kompatibel).
- Pustaka **SFML 2.4.2** (`sfml-graphics`, `sfml-window`, `sfml-system`, `sfml-audio`).

**Langkah Build (Windows / MinGW):**
```bash
g++ -std=c++17 src/*.cpp -Iinclude -IC:/SFML-2.4.2/include -LC:/SFML-2.4.2/lib -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -o playable/YouKnowBall.exe
```
*(Sesuaikan jalur `-I` dan `-L` dengan lokasi instalasi SFML di perangkat Anda, lalu jalankan `playable/YouKnowBall.exe` agar executable dapat membaca folder `assets/` yang berada sejajar dengannya).*

---

## Kontrol & Mekanisme Permainan

| Aksi | Input Kontrol |
| :--- | :--- |
| Mengarahkan tongkat biliar (*Aiming*) | Gerakkan kursor **Mouse** di sekitar bola putih |
| Mengatur kekuatan pukulan (*Power Gauge*) | Tahan **Klik Kiri Mouse** dan tarik mundur sesuai indikator daya |
| Membatalkan tembakan & membidik ulang (*Reset Power*) | Tekan tombol **`Space`** saat sedang menahan klik kiri / mengisi daya pukulan untuk mereset kekuatan ke 0 dan kembali membidik |
| Melepaskan tembakan (*Shoot*) | Lepaskan **Klik Kiri Mouse** |
| Menempatkan bola putih (*Ball-in-Hand*) | Arahkan kursor **Mouse** ke posisi meja yang valid lalu **Klik Kiri** |
| Membuka atau menutup menu jeda (*Pause*) | Tekan tombol **`Esc`** |

---

## Arsitektur Kode & Penerapan OOP

### Pilar Pemrograman Berorientasi Objek

1. **Encapsulation:** Seluruh state internal entitas seperti posisi dan kecepatan `Ball`, parameter `Cue`, batas geometri `Table`, serta operasi baca/tulis file di `StorageManager` dibungkus secara privat dan hanya diakses melalui antarmuka publik yang tervalidasi.
2. **Abstraction:** Logika simulasi fisika (`PhysicsEngine`) dipisahkan sepenuhnya dari evaluasi aturan permainan (`GameRules`) melalui orkestrasi *8-phase state machine* di dalam `MatchSession`.
3. **Inheritance:** Kelas pengendali pemain (`HumanController` dan `BotController`) mewarisi antarmuka dasar dari kelas abstrak `PlayerController`.
4. **Polymorphism:** `MatchSession` mengeksekusi giliran pemain secara polimorfik melalui objek `ShotCommand` tanpa perlu membedakan apakah giliran tersebut dikendalikan oleh manusia maupun AI.

### Ringkasan Modul (`include/` & `src/`)

| Modul / Kelas | Tanggung Jawab Utama |
| :--- | :--- |
| `main.cpp` & `GameApp` | Titik masuk program (*entry point*), manajemen *game loop* utama, *delta time*, dan konfigurasi window SFML. |
| `ScreenManager` | Mengelola perpindahan antar-layar UI (*Main Menu*, *Match Setup*, *Gameplay*, *Pause*, *Settings*, *How to Play*, *Results*, *History*). |
| `MatchSession` | Mengatur alur pertandingan menggunakan *8-phase state machine* dan koordinasi giliran pemain. |
| `GameRules` | Mengevaluasi aturan resmi biliar **8-Ball** (*open table*, *solids/stripes*, bola 8) dan **9-Ball** (*lowest-numbered ball first*, bola 9), termasuk validasi *foul*, *scratch*, *respot*, serta kondisi menang/kalah. |
| `PhysicsEngine` | Menghitung pergerakan bola, gesekan kain meja, tumbukan elastis antar-bola, pantulan dinding, dan deteksi lubang (*pocket*). |
| `PlayerController`, `HumanController`, `BotController` | Abstraksi input pemain manusia (mouse & keyboard) serta pengambilan keputusan otomatis lawan komputer (`BotController`) melalui `ShotCommand`. |
| `Player`, `Ball`, `Cue`, `Table`, `TableGeometry`, `PocketData` | Representasi entitas permainan, struktur data koordinat meja, dan geometri lubang biliar. |
| `AudioManager` | Mengatur pemutaran musik latar (`.ogg`) serta efek suara tumbukan dan antarmuka (`.wav`) sesuai pengaturan volume. |
| `StorageManager` | Menangani penyimpanan dan pemuatan data riwayat pertandingan (*Match History*) serta preferensi aplikasi. |
| `GameStructs.hpp` & `GameTypes.hpp` | Definisi tipe data enumerasi (*enum*), status fase pertandingan, dan struktur pertukaran data antar-modul. |

---

## Struktur Direktori

```text
YouKnowBall/
├── assets/                     # Aset mentah pengembangan (audio, sprite bola, font)
│   ├── audio/
│   │   ├── music/              # Musik latar (main_menu.ogg, gameplay.ogg)
│   │   ├── sfx/                # 23 efek suara tumbukan bola, dinding, lubang, & UI (.wav)
│   │   └── LICENSES.md         # Atribusi dan lisensi aset audio
│   ├── balls/                  # Sprite tekstur bola biliar 00-15 (ball_00.png - ball_15.png)
│   └── fonts/                  # Tipografi Source Sans 3 (Regular & Bold) beserta LICENSE.txt
├── include/                    # 19 file header C++ (.hpp) definisi kelas & struktur data
├── src/                        # 15 file implementasi C++ (.cpp) termasuk main.cpp
├── playable/                   # Paket rilis siap pakai (Windows)
│   ├── YouKnowBall.exe         # Executable utama permainan
│   ├── *.dll                   # Pustaka runtime SFML 2.4.2, OpenAL, dan MinGW
│   ├── assets/                 # Salinan aset runtime yang dibaca oleh executable
│   └── licenses/               # Salinan lisensi pustaka pihak ketiga untuk distribusi
├── licenses/                   # Dokumentasi lisensi SFML (zlib/png) & 17 pustaka dependensi
└── README.md                   # Dokumentasi utama repositori
```

---

## Lisensi & Atribusi Aset

- **Kode Sumber:** Dikembangkan untuk keperluan akademik pada Program Studi Ilmu Komputer, Universitas Negeri Jakarta.
- **Pustaka & Dependensi:** Menggunakan **SFML 2.4.2** (lisensi *zlib/libpng*) beserta pustaka pendukung (*FreeType, OpenAL, libogg, libvorbis, FLAC, libpng, libjpeg-turbo, zlib*, dan *MinGW runtime*). Seluruh berkas lisensi resmi tercantum di dalam folder `licenses/` dan `licenses/NOTICE.txt`.
- **Aset Font & Audio:** Menggunakan font **Source Sans 3** (*SIL Open Font License*) di `assets/fonts/LICENSE.txt` serta aset audio berlisensi terbuka yang terdokumentasi di `assets/audio/LICENSES.md`.
