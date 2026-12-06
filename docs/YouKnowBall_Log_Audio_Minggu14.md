# Log Implementasi Audio YouKnowBall (Minggu 14)

## 1. Ringkasan Pengerjaan

Pekerjaan Minggu 14 menyelesaikan integrasi musik latar, efek suara gameplay dan antarmuka, serta pengaturan volume independen (WBS 5.9 dan WBS 5.10) pada workspace terbaru `YouKnowBall-Minggu 13-latest` dengan mempertahankan seluruh hasil UI, pocket repair, fisika, aturan permainan, dan animasi persiapan tembakan Bot Easy dari Minggu 13.

## 2. Aset Audio yang Digunakan dan Pengolahannya

Seluruh file sumber disalin ke dalam folder proyek `assets/audio/` tanpa mengubah isi Audio Library asli. Rincian sumber dan lisensi dicatat pada `assets/audio/LICENSES.md`.

- **Musik Latar (`assets/audio/music/`, OGG Vorbis `-q:a 6`, 44,1 kHz stereo, 0 clipping):**
  - `main_menu.ogg` (1,03 MB, 48,596 dtk, seam diff 0,0016): berasal dari `lofi_retro_ps1_distant_skyline_city_lights_01.wav` (Abstraction / Tallbeard Studios, tercatat CC0 1.0 pada `MANIFEST.csv`). Diputar pada Main Menu, Match Setup, History, Detail, How to Play, Settings dari Menu, dan konfirmasi Exit.
  - `gameplay.ogg` (856 KB, 41,715 dtk, seam diff 0,0060): berasal dari `curious_science_explainer_batteries_not_included_01.wav` (Abstraction / Tallbeard Studios, tercatat CC0 1.0 pada `MANIFEST.csv`). Diputar pada Gameplay 8-Ball/9-Ball, Pause, Settings dari Pause, Results, dan Rematch.
- **Efek Suara (`assets/audio/sfx/`, WAV PCM 16-bit 44,1 kHz stereo, 0 clipping, hening awal/akhir dipangkas bersih):**
  - Sumber: Pool And Billiards SFX oleh Suraj Kispotta (CC0 1.0, `License.txt.txt`).
  - Cue hit: `ball_shoot_1.wav` sampai `ball_shoot_4.wav` (4 variasi).
  - Ball collision: `ball_collide_ball_1.wav` sampai `ball_collide_ball_5.wav` (5 variasi konsisten berkarakter klik fenolik; `ball_collide_ball_6.wav` yang berkarakter tumpul di 1406 Hz tidak disertakan).
  - Cushion collision: `ball_collide_wall_1.wav` sampai `ball_collide_wall_3.wav` (3 variasi dengan ramp awal 0,4 ms pada `wall_2` agar tidak menimbulkan klik di sampel pertama).
  - Pocket: `ball_dropped_in_hole.wav` (hembusan hening awal 24 ms dipangkas agar sinkron saat bola masuk; `ball_roll_in_hole.wav` berdurasi 5,57 detik tidak dipakai karena jauh lebih panjang dari animasi masuk 0,28 detik).
  - UI dan giliran: `menu_click_button.wav`, `player_turn.wav`, `ui_change_1.wav`, dan `ui_change_2.wav` (seluruh hening akhir 1,2 sampai 1,6 detik dipangkas bersih).

## 3. Perubahan AudioManager dan Integrasi Sistem

- **`include/AudioManager.hpp` dan `src/AudioManager.cpp`:**
  - Menggunakan API SFML 2.4.2 Audio (`sf::Music` streaming untuk BGM dengan loop aktif, `sf::SoundBuffer` dimuat sekali saat `initialize()`, dan pool 16 `sf::Sound` yang dibersihkan sebelum buffer dihancurkan pada `shutdown()`).
  - Transisi BGM berjalan non-blocking melalui `AudioManager::update(deltaTime)` dengan fade-out 0,35 detik dan fade-in 0,40 detik hanya ketika konteks berpindah antara menu dan pertandingan. Navigasi antar halaman dalam konteks yang sama, Pause, Resume, Settings dari Pause, dan Rematch tidak memulai ulang musik.
  - Batas suara bersamaan per kategori diterapkan (6 untuk tumbukan bola, 4 untuk cushion, 3 untuk pocket) dengan pemilihan variasi anti-ulang, prioritas tumbukan lebih keras saat break padat, serta penggantian slot terlama untuk event diskrit (pocket, cue hit, UI, giliran) agar tidak pernah terlewat.
  - Kalibrasi gain per kategori menempatkan musik di latar belakang, cue hit dan tumbukan keras di depan, pantulan cushion lebih lembut dari benturan bola, serta suara UI tetap singkat.
  - Kegagalan pemuatan berkas ditangani secara aman sehingga game tetap dapat dimainkan tanpa audio.
- **`include/PhysicsEngine.hpp` dan `src/PhysicsEngine.cpp`:**
  - Menambahkan pencatatan observasional `CollisionSoundEvent` (jenis benturan bola atau cushion dan intensitas terukur dari kecepatan normal relatif) beserta cooldown per pasangan bola (45 ms) dan per bola pada cushion (55 ms) agar substep fisika tidak memicu spam suara. Parameter dan kalkulasi fisika tidak diubah sama sekali.
- **`include/MatchSession.hpp` dan `src/MatchSession.cpp`:**
  - Menghubungkan `AudioManager*` opsional melalui `setAudioManager()`.
  - Memicu `CUE_HIT` satu kali saat `submitShot()` mengeksekusi pukulan sah manusia maupun Bot Easy, mengalirkan event benturan bola/cushion saat `SIMULATING`, memicu `BALL_POCKETED` tepat satu kali per `PocketEntry` baru tanpa duplikasi saat respot/restart/rematch, dan memicu `PLAYER_TURN` hanya ketika `switchTurn()` benar-benar mengganti pemain aktif.
- **`src/GameApp.cpp`, `include/ScreenManager.hpp`, `src/ScreenManager.cpp`, `include/GameTypes.hpp`, dan `include/GameStructs.hpp`:**
  - Menambahkan `SoundType::UI_CHANGE` dan `SoundType::PLAYER_TURN`, serta memperbarui nilai awal default `AppSettings` menjadi Music Volume 25% dan SFX Volume 75% saat `data/settings.txt` belum ada (pengaturan pengguna yang sudah tersimpan tetap dipertahankan).
  - `GameApp` menginisialisasi `AudioManager`, memulai Main Menu Theme, memperbarui transisi fade tiap frame, dan memanggil `audioManager.shutdown()` saat aplikasi ditutup.
  - `ScreenManager` menyinkronkan konteks musik pada setiap perpindahan layar, memisahkan `UI_CLICK` (aksi tombol) dan `UI_CHANGE` (perubahan opsi setup, display mode, tab panduan, serta satu bunyi umpan balik saat melepas slider SFX), serta menerapkan preview volume langsung di Settings dengan pengembalian otomatis ke nilai tersimpan jika pengguna memilih Batal atau `Esc`.

## 4. Kalibrasi Gain Audio Pasca Playtest Headset

Berdasarkan uji dengar langsung pengguna menggunakan headset, dilakukan kalibrasi gain terarah tanpa mengubah pemilihan aset, karakter bunyi, fisika, aturan, maupun sistem pemicu audio:

- **BGM (+10%, 1,10x / +0,83 dB):** Diterapkan secara linear pada `AudioManager::trackBaseGain` (`MAIN_MENU` `0,550 -> 0,605`, `GAMEPLAY` `0,620 -> 0,682`) sehingga berkas OGG tetap bebas clipping (`-0,74 dBFS` dan `-2,13 dBFS`), bebas re-encoding ulang, dan seam loop tetap utuh (`0,0016` dan `0,0060`).
- **SFX (+35%, target 1,35x / +2,61 dB):** Memanfaatkan headroom gain runtime SFML hingga `1,000` terlebih dahulu agar tidak terpotong clamp `100,0`, kemudian menambahkan penguatan offline dari sumber asli Audio Library hanya pada 3 kategori impact dengan soft-knee ceiling `-0,50 dBFS` (4x true-peak `<= -0,33 dBTP`, 0 clipping). Untuk mencegah distorsi mix saat break padat, tumpukan `>= 3` tumbukan bola bersamaan diberi reduksi headroom polifoni ringan (`1 / sqrt(1 + 0,18 * (n - 1))`) tanpa menurunkan kekuatan benturan tunggal atau utama.

| Kategori | Gain Offline | Gain Runtime (Lama -> Baru) | Peak Aset (Lama -> Baru) | RMS Aset (Lama -> Baru) | Kenaikan Efektif (100%) | Clip |
|---|---|---|---|---|---|---|
| Main Menu BGM | 1,000x | 0,550 -> 0,605 | -0,74 -> -0,74 dBFS | -15,56 -> -15,56 dBFS | +0,83 dB (1,100x) | 0 |
| Gameplay BGM | 1,000x | 0,620 -> 0,682 | -2,13 -> -2,13 dBFS | -17,83 -> -17,83 dBFS | +0,83 dB (1,100x) | 0 |
| Cue Hit (`shoot_1..4`) | 1,350x | 1,000 -> 1,000 | -4,11..-1,95 -> -1,50..-0,50 dBFS | -31,40..-28,60 -> -28,95..-26,17 dBFS | +2,44..+2,61 dB (1,324..1,350x) | 0 |
| Ball Collision (`ball_1..5`) | 1,323x | 0,980 -> 1,000 | -5,46..-2,57 -> -3,03..-0,54 dBFS | -30,85..-26,54 -> -28,42..-24,16 dBFS | +2,55..+2,61 dB (1,342..1,350x) | 0 |
| Ball Pocketed (`dropped`) | 1,188x | 0,880 -> 1,000 | -1,48 -> -0,53 dBFS | -28,63 -> -27,18 dBFS | +2,56 dB (1,343x) | 0 |
| Cushion Hit (`wall_1..3`) | 1,000x | 0,620 -> 0,837 | -7,23..-3,35 -> tetap | -21,89..-15,71 -> tetap | +2,61 dB (1,350x) | 0 |
| UI Change (`ui_change_1..2`) | 1,000x | 0,720 -> 0,972 | -11,94..-8,82 -> tetap | -37,55..-32,75 -> tetap | +2,61 dB (1,350x) | 0 |
| UI Click (`menu_click`) | 1,000x | 0,500 -> 0,675 | -2,25 -> tetap | -18,11 -> tetap | +2,61 dB (1,350x) | 0 |
| Player Turn (`player_turn`) | 1,000x | 0,480 -> 0,648 | -4,62 -> tetap | -25,80 -> tetap | +2,61 dB (1,350x) | 0 |

## 5. Penyempurnaan Gameplay Audio (Opsi B + Continuous Rolling + Gain Headroom)

Menindaklanjuti hasil investigasi pada `YouKnowBall_Investigasi_Gameplay_Audio.md` yang disetujui pengguna, dilakukan penyempurnaan menyeluruh khusus audio gameplay tanpa mengubah Main Menu BGM, Gameplay BGM, SFX UI, desain antarmuka, geometri pocket/cushion, parameter fisika, `GameRules`, `BotController`, maupun `StorageManager`:

- **Pipeline offline reproducible (`scripts/prepare_audio.py` -> `assets/audio/sfx/`):**
  - Seluruh gameplay SFX diekspor sebagai **WAV PCM 16-bit 44,1 kHz mono** agar mendukung spatial panning SFML 2.4.2 / OpenAL, dengan kompensasi hukum pan mono OpenAL (`~-3,95 dB`) dan peningkatan kenyaringan gameplay +3 sampai +5 dB secara aman (`0` clipping).
  - Artefak hard noise gate dan blip hantu `90-115 ms` pada `ball_shoot_1..4` dan `ball_collide_ball_3..4` dibersihkan; `ball_shoot` diberi bodi kayu hangat di `380 Hz`; variasi `ball_collide_ball_1..5` diberi karakter resonansi mikro yang berbeda dalam satu ruang meja/lounge singkat (`~150 ms`); `ball_collide_wall_3` disamakan level dan dihaluskan decay-nya agar konsisten dengan `wall_1`/`wall_2`.
  - Lapisan timbre pelan (`ball_shoot_soft_1..2`, `ball_collide_ball_soft_1..2`, `ball_dropped_in_hole_soft`) disiapkan agar pukulan/sentuhan pelan terdengar lebih lembut dan hangat.
  - Pocket audio (`ball_dropped_in_hole.wav`) dirangkai menjadi satu transisi utuh dari `ball_roll_in_hole.wav` (`0-220 ms` entry roll) + drop bersih (`~115 ms`) + settle (`~225 ms`) + ekor rongga singkat agar selaras dengan animasi jatuh `0,28 dtk`.
  - Aset rolling kain meja (`ball_roll_felt.wav`, `3,20 dtk` mono, `seamDiff = 0,00000`, sebaran RMS segmen `0,86 dB`, peak `-7,20 dBFS`) dibuat secara deterministik dari komponen getaran slate terfilter `ball_roll_in_hole.wav` yang dipadukan tekstur kain lembut.
- **Metadata observasional & per-segment cooldown (`PhysicsEngine` & `MatchSession`):**
  - `CollisionSoundEvent` kini menyertakan `impactSpeed`, `substepOffsetSeconds`, `posX`, dan `surfaceId`, sementara `PocketSoundEvent` menyertakan `entrySpeed` dan `posX` tanpa mengubah kontrak `PocketEntry` maupun kalkulasi fisika.
  - Rentang kecepatan suara disesuaikan dengan `maxLaunchSpeed = 1550 px/s` (`maxBallSoundSpeed = 1450`, `maxCushionSoundSpeed = 1350`). Cooldown pasangan bola diturunkan ke `18 ms`, dan cooldown cushion menjadi berbasis segmen (`22 ms` segmen sama, `8 ms` segmen berbeda) sehingga pantulan jaw ganda (`32,4 ms`) tidak lagi terbuang.
- **Upgrade playback di `AudioManager`:**
  - Pool SFX diskrit diperluas menjadi `20` slot (`BALL_COLLISION = 8`, `CUSHION_HIT = 5`, `BALL_POCKETED = 4`) dengan perlindungan tidak mencuri slot segar `< 25 ms`, antrean micro-stagger break (`3,4 ms` per gelombang, maks `26 ms`), skala headroom polifoni break, kurva dinamika psikoakustik (`x^1,10..1,28`), serta panning meja halus (`±32%`, `attenuation = 0` pada radius satuan).
  - Ditambahkan `2` voice rolling khusus (`rollingVoices`, terpisah dari pool tumbukan) dengan offset loop terdekorelasi (`0,0 s` dan `1,58 s`), smoothing eksponensial + hysteresis anti-stutter, pelacakan panning X meja, serta sinkronisasi penuh dengan `pauseMatch()`, `resumeMatch()`, `restartMatch()`, `rematch()`, pocket capture, dan `SFX Volume = 0%`.

### Hasil Pengukuran Rekaman Live Native SFML/OpenAL Soft (Sebelum vs Sesudah Opsi B)

| Rekaman Native OpenAL (100% Volume) | Peak (dBFS) | True Peak 4x (dBTP) | RMS (dBFS) | Clip | Stereo L-R Diff | Voice Steal |
|---|---:|---:|---:|---:|---:|---:|
| Sebelum: Break 8-Ball (SFX 100%, BGM 0%) | **+4,64** | **+4,64** | -29,30 | **40** | 0,0000 | 2 |
| Sesudah: Break 8-Ball (SFX 100%, BGM 0%) | **-1,20** | **-1,10** | **-27,89** (`+1,41 dB`) | **0** | 0,5933 | **0** |
| Sebelum: Break 8-Ball (BGM 100% + SFX 100%) | **+4,66** | **+4,66** | -21,71 | **45** | 0,4952 | 2 |
| Sesudah: Break 8-Ball (BGM 100% + SFX 100%) | **-1,03** | **-1,03** | **-21,52** (`+0,19 dB`) | **0** | 0,5572 | **0** |
| Sebelum: Suite Dinamika + Jaw + Pocket (SFX 100%) | **+1,94** | **+1,94** | -30,30 | **6** | 0,0178 | 0 |
| Sesudah: Suite Dinamika + Jaw + Pocket (SFX 100%) | **-2,86** | **-2,86** | **-27,14** (`+3,16 dB`) | **0** | 0,3225 | **0** |
| Sesudah: Break 9-Ball (SFX 100%) | -3,86 | -3,86 | -28,49 | 0 | 0,5520 | 0 |
| Sesudah: Rolling 1 Bola hingga Berhenti | -8,39 | -8,27 | -36,77 | 0 | 0,3696 (`1` start) | 0 |
| Sesudah: Jaw Rattle (4 kontak cushion) | -6,86 | -6,68 | -27,25 | 0 | 0,2410 | 0 |
| Sesudah: Pocket Pelan vs Cepat | -4,23 | -4,23 | -26,40 | 0 | 0,0000 (mid pocket) | 0 |

Seluruh berkas bukti rekaman native (baik **Actual-Volume A/B** maupun **Loudness-Matched A/B**) dan grafik waveform tersedia di `build/audio_investigation/ab_final_native/` dan `build/audio_investigation/plots/final_live_before_vs_after.png`.

## 6. Hasil Build dan Pengujian

Kompilasi Release (`build/playable/YouKnowBall.exe`), Debug (`build/debug/YouKnowBall.exe`), dan uji kompatibilitas `-std=gnu++11` lulus dengan 0 error dan 0 warning menggunakan SFML 2.4.2 Audio (`-lsfml-audio`) beserta 7 DLL audio UCRT64 (`sfml-audio-2.dll`, `libopenal-1.dll`, `libogg-0.dll`, `libvorbis-0.dll`, `libvorbisenc-2.dll`, `libvorbisfile-3.dll`, `libFLAC.dll`). Seluruh aset audio terbaru dan `LICENSES.md` telah disinkronkan identik ke `assets/audio/`, `build/playable/assets/audio/`, `build/debug/assets/audio/`, dan `bin/assets/audio/`.

| Pengujian | Hasil | Ringkasan |
|---|---|---|
| Build Release, Debug, dan C++11 (`gnu++11`) | Lulus | 0 error, 0 warning |
| `pocket_geometry_tests` | Lulus | 340/340 assertion geometri pocket dan cushion lulus |
| `pocket_rules_tests` | Lulus | 12/12 pengujian aturan 8-Ball dan 9-Ball lulus |
| `pocket_week13_native` (Release & Debug) | Lulus | 6 pocket, animasi masuk, pause/resume, scratch, respot, dan overlay debug lulus |
| `week14_audio_tests` | Lulus | 49/49 assertion lulus: seluruh 41 skenario baseline (BGM, fade, cue manusia/Bot Easy, break, pocket, Settings, mute, determinisme simulasi bit-for-bit Audio ON vs OFF) ditambah 8 pengujian baru untuk kontinuitas rolling (`1` start tanpa stutter), panning spasial kiri/kanan vs UI centered, pantulan jaw ganda `32 ms`, serta lifecycle rolling pada Pause, Resume, Restart, dan SFX Mute 0% |
| Rekaman Live Native OpenAL Soft (8 skenario) | Lulus | Seluruh 8 skenario termasuk 100% BGM + 100% SFX berada di bawah `-1,03 dBFS` / `-1,03 dBTP` dengan `0` clipping dan `0` voice stealing |
| Smoke Launch Standalone (`build/playable/YouKnowBall.exe`) | Lulus | Berjalan mandiri dari `build/playable/` tanpa PATH MSYS2, seluruh DLL audio dan aset terbaru dimuat tanpa error |

## 7. Kendala dan Catatan Integrasi untuk Argo dan Satya

- **Verifikasi pendengaran akhir (Auditory Acceptance):** Seluruh metrik teknis pada rekaman live OpenAL Soft (`-1,03 dBFS`, `-1,03 dBTP`, `0` clipping, `0` voice steal, peningkatan kenyaringan +3,16 dB pada suite gameplay, dan rolling envelope kontinu) telah lulus, namun lingkungan pengujian ini tidak dapat mendengarkan keluaran headset secara subjektif. Pengujian penerimaan akhir perlu dilakukan langsung oleh pengguna melalui `build/playable/YouKnowBall.exe` serta rekaman A/B di `build/audio_investigation/ab_final_native/`.
- **Review Git:** Perubahan Minggu 14 diajukan melalui branch terpisah. Penilaian audio memakai headset tetap menjadi bagian dari review tim.
- **Konfirmasi lisensi BGM:** Data pembuat dan lisensi CC0 1.0 kedua BGM berasal dari `MANIFEST.csv` lokal dan dicatat di `assets/audio/LICENSES.md`; disarankan memeriksa ulang halaman sumber Tallbeard Studios sebelum publikasi terbuka di GitHub.
- **Integrasi Dev-C++ (`Makefile.win`):** `Makefile.win` sudah menautkan `-lsfml-audio`, seluruh kode baru kompatibel dengan `-std=gnu++11`, `StorageManager` tidak diubah, dan salinan `assets/audio/` sudah disinkronkan ke `bin/assets/audio/` agar build Dev-C++ langsung menemukan aset audio.
