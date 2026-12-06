# Investigasi Kualitas Audio Gameplay YouKnowBall

## 1. Ringkasan Akar Masalah

Kesan kaku, kurang natural, dan kurang halus pada SFX meja biliar bukan disebabkan oleh kekurangan volume atau kerusakan akibat skrip pemrosesan sebelumnya (`prepare_audio.py` tercatat kehilangan energi `0,0000%` dan pergeseran spectral centroid `0 Hz` pada jendela aktif yang sama). Hasil inspeksi kode aktual, analisis waveform dan spektrogram, telemetri 10 skenario simulasi, serta rekaman keluaran native SFML 2.4.2 / OpenAL Soft membuktikan bahwa sumber masalah merupakan **kombinasi dua faktor yang saling memperkuat**:

1. **Keterbatasan karakter aset mentah di paket CC0 sumber:** Hampir seluruh SFX gameplay mentah telah melalui hard noise gate ekstrem hingga nol digital (`-138,5 dBFS`), memiliki durasi peluruhan `-20 dB` hanya `5 ms`, menyisakan artefak blip hantu di `95-105 ms` (`ball_shoot_1..4`, `ball_collide_ball_3..4`), memiliki `ball_dropped_in_hole.wav` yang terpotong menjadi 4 klik terpisah oleh celah hening `200 ms`, variasi antar file berkorelasi tinggi (`xcorr 0,67-0,96`), dan `ball_collide_wall_3.wav` lebih keras `+5,2` sampai `+6,2 dB` dibanding `wall_1`/`wall_2`.
2. **Kelemahan playback dan integrasi fisika-ke-audio:** Seluruh 16 substep fisika dikumpulkan dan diputar bersamaan pada akhir satu frame `16,67 ms` sehingga break 8-Ball (`17` tumbukan valid) menumpuk pada milidetik yang sama, menghasilkan clipping bus mix `+4,64 dBFS` (`40` sampel) pada rekaman native OpenAL Soft, membuang `9` tumbukan via `WEAK_COLLISION_STAGGER`, serta memotong `2` suara di `0 ms`. Di samping itu, `cushionCooldownSeconds = 55 ms` menelan pantulan jaw kedua (`32,4 ms`), rentang kecepatan suara jenuh pada `52%` power (`800 px/s` vs `maxLaunchSpeed = 1550 px/s`), kurva intensitas terlalu sempit (`CUE_HIT` hanya 6 dB), pocket memakai intensitas tetap `0,90`, dan seluruh SFX stereo menonaktifkan spatial panning OpenAL (`StereoLRDiff = 0,0000`).

**Keterbatasan evaluasi:** Investigasi ini berbasis analisis kode, DSP/spektrogram, telemetri 10 skenario, dan rekaman native OpenAL Soft, tanpa evaluasi dengar langsung dari speaker/headset di lingkungan pengujian. Untuk itu, disiapkan 4 paket uji dengar A/B pada tingkat RMS identik (`±0,00 dB`) agar keputusan final dapat divalidasi langsung dengan headset pengguna.

---

## 2. Tabel Temuan Investigasi

| Temuan | Bukti | Dampak | Rekomendasi | Prioritas |
|---|---|---|---|---|
| **A. Frame-quantized event batching & mix clipping saat break** | Pada skenario `06_break_8ball`, seluruh `17` benturan valid dalam 4 substep (`312,50-315,63 ms`) diputar serentak di `316,67 ms` (`MaxF = 17`). Rekaman native `native_openal_break_8ball.wav` menunjukkan seluruh suara break menyatu jadi satu ledakan `30 ms` dengan puncak `+4,64 dBFS` (`1,7057`, `40` sampel clip). | Break kehilangan ritme rentetan khas biliar, terdengar seperti satu letupan keras dan terdistorsi. | Kirim offset substep (`substepOffsetSeconds`) dari `PhysicsEngine` ke antrean tunda mikro di `AudioManager` (`2-18 ms` cascade alami) dan terapkan reduksi polifoni lebih terukur saat `>= 2` tumbukan beruntun. | **P0 (Sangat Tinggi)** |
| **B. Hard noise gate & artefak blip hantu pada aset mentah** | Analisis envelope 10 ms aset mentah memperlihatkan `ball_shoot_1..4` dan `ball_collide_ball_3..4` terputus ke `-inf` di `35-45 ms` lalu memunculkan blip hantu `-28` sampai `-33 dB` di `90-115 ms` (terlihat jelas di rekaman native pada `190 ms` dan `520 ms`). `ball_collide_ball_1,2,5` mati mendadak di `20-35 ms`. | Setiap pukulan dan benturan terdengar kering, terpotong tajam, dan memunculkan klik ganda artifisial tanpa resonansi meja atau ruangan. | Pangkas bersih sebelum celah `-inf` (`0-44 ms`), tambahkan tail early-reflection ruang/meja singkat (`~150-175 ms`) yang lembut, serta tambahkan sedikit bodi kayu `380 Hz` pada `ball_shoot` yang terlalu tipis (`76-85%` energi di `1,2-4 kHz`). | **P0 (Sangat Tinggi)** |
| **C. Pocket audio terputus-putus & tidak sinkron dengan animasi 0,28 dtk** | `ball_dropped_in_hole.wav` terdiri dari 4 klik terpisah (`0 ms`, `310 ms`, `550 ms`, `680 ms`) dengan celah `-138,5 dBFS` selama `200 ms` tepat di tengah animasi jatuh `0,28 s`, sementara `MatchSession.cpp:314` mematok intensitas tetap `0,9f` meski kecepatan masuk bervariasi `230,5 px/s` vs `1348,9 px/s` (`5,85x`). | Bola terasa langsung berbunyi keras di bibir lubang lalu hening saat turun, kemudian berbunyi lagi setelah sprite hilang; bola pelan dan kencang terdengar identik. | Rangkai aset pocket 2 tahap dari pustaka yang ada: cuplikan singkat `ball_roll_in_hole.wav` (`240 ms` halus di awal) + drop bersih `ball_dropped_in_hole.wav` di `~120 ms` + settle lembut di `~225 ms` (selaras `0,28 s`), dan teruskan kecepatan masuk ke `AudioManager` untuk skala intensitas. | **P0 (Sangat Tinggi)** |
| **D. Kurva dinamika terlalu sempit & jenuh sejak 52% power** | `Cue.cpp:56` memakai `maxLaunchSpeed = 1550 px/s`, sedangkan `PhysicsEngine.cpp:16-18` mematok batas maksimum `800 px/s` (bola) dan `740 px/s` (cushion). Pada `05_two_ball_fast`, benturan `1444 px/s` dan `829 px/s` sama-sama menghasilkan `intensity = 1,00`. `AudioManager.cpp:110` memberi `CUE_HIT` rentang hanya `0,50-1,00` (`6 dB`), sehingga pukulan 12% sudah `-4,0 dB` dari maksimum. | Pukulan pelan terasa terlalu keras dan pukulan 55%-100% terdengar datar tanpa graduasi tenaga. | Naikkan plafon kecepatan ke `~1450 px/s` (bola) dan `~1350 px/s` (cushion), ubah kurva gain menjadi cembung psikoakustik (`x^1.25..1.35`, lantai `CUE_HIT` `~0,22`, bola `~0,12`), serta sediakan 2 lapisan timbre (hangat/pelan vs tegas/keras) atau variasi yang dipetakan ke intensitas. | **P1 (Tinggi)** |
| **E. `WEAK_COLLISION_STAGGER` & voice stealing pada frame break** | Karena `elapsedClock` tidak bertambah di dalam loop event satu frame (`MatchSession.cpp:301`), `WEAK_COLLISION_STAGGER` (`18 ms`) membuang `9/17` tumbukan pada `06_break_8ball` dan `2/14` pada `07_break_9ball`. `catLimit = 6` menyebabkan `2` voice stealing yang memotong suara sebelumnya di `0 ms` (`Cut20 = 2`). | Detail benturan sekunder saat break hilang mendadak dan dua suara awal terpotong sebelum sempat terdengar. | Hilangkan drop berbasis `elapsedClock` diam di dalam frame setelah antrean micro-stagger aktif, naikkan batas `BALL_COLLISION` sementara dari `6` menjadi `8` (dalam pool `16`-`20` slot), dan larang pencurian slot yang usianya `< 25 ms`. | **P1 (Tinggi)** |
| **F. Cooldown cushion 55 ms menelan pantulan jaw kedua** | Pada skenario `09_jaw_rattle`, bola mengenai jaw kanan pada `95,65 ms` (`1072,9 px/s`) lalu memantul ke jaw kiri pada `128,08 ms` (`866,8 px/s`, selang `32,43 ms`). Cooldown per bola `55 ms` membuang pantulan jaw kedua (`dropped_cd = 1`). Sementara cooldown bola `45 ms` membuang `5` re-kontak solver `1-2 ms` yang memang perlu disaring. | Bola yang terlihat memantul cepat antar dua jaw pocket hanya mengeluarkan satu bunyi cushion, terasa tidak sinkron dengan visual. | Turunkan `cushionCooldownSeconds` dari `55 ms` ke `18-22 ms` (atau catat per segmen cushion) dan turunkan `ballPairCooldownSeconds` dari `45 ms` ke `18-20 ms` untuk tetap menahan spam solver tanpa membuang pantulan cepat. | **P1 (Tinggi)** |
| **G. Aset gameplay stereo menonaktifkan panning OpenAL & ketimpangan `wall_3`** | Seluruh file `assets/audio/sfx/ball_*.wav` berformat 2-kanal stereo dengan isi dual-mono (`LRdif = 0,00`), sehingga SFML 2.4.2 / OpenAL tidak dapat menerapkan `setPosition()` (`StereoLRDiff = 0,0000` di rekaman native). Selain itu, `ball_collide_wall_3.wav` memiliki RMS `-15,7 dB` vs `wall_1`/`wall_2` (`-20,9/-21,9 dB`) dan terpotong mendadak di `70 ms`. | Semua benturan di kiri maupun kanan meja terkumpul kaku di tengah kepala pada headset, dan pantulan cushion yang kebetulan memilih `wall_3` melonjak `+5-6 dB`. | Konversi SFX gameplay ke 1-kanal mono agar mendukung stereo panning halus berbasis koordinat `X` meja (`±45%` lebar stereo di OpenAL), serta samakan RMS dan haluskan decay `ball_collide_wall_3.wav`. | **P2 (Menengah)** |

---

## 3. Ringkasan Telemetri 10 Skenario Diagnostik

Hasil eksekusi `build/audio_investigation/audio_diagnostics.exe` pada kode produksi aktual (tanpa modifikasi fisika):

| Skenario | Power | Raw Ball | Prod Ball | Drop CdB | Jenuh Ball | Raw Cush | Prod Cush | Drop CdC | Jenuh Cush | Max/Frame | WeakDrop | Steal (`<20ms`) | Pocket |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `01_shot_low` | 12% | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| `02_shot_med` | 50% | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 1 | 0 | 0 | 0 |
| `03_shot_max` | 100% | 0 | 0 | 0 | 0 | 3 | 3 | 0 | **2** | 1 | 0 | 0 | 0 |
| `04_two_ball_slow` | 12% | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 |
| `05_two_ball_fast` | 95% | 3 | 3 | 0 | **2** | 3 | 3 | 0 | **1** | 1 | 0 | 0 | 0 |
| `06_break_8ball` | 98% | 36 | 17 | 5 | **5** | 3 | 3 | 0 | **1** | **17** | **9** | **2 (2)** | 1 |
| `07_break_9ball` | 98% | 19 | 14 | 3 | **3** | 9 | 9 | 0 | **1** | **11** | **2** | **2 (2)** | 1 |
| `08_cushion_bank` | 65% | 0 | 0 | 0 | 0 | 4 | 4 | 0 | 0 | 1 | 0 | 0 | 0 |
| `09_jaw_rattle` | 78% | 0 | 0 | 0 | 0 | 6 | 5 | **1** | **1** | 1 | 0 | 0 | 0 |
| `10a_pocket_slow` | 18% | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 |
| `10b_pocket_fast` | 90% | 1 | 1 | 0 | **1** | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 |

---

## 4. Perbandingan Tiga Pendekatan (Opsi A vs Opsi B vs Opsi C)

| Aspek | Opsi A: Aset Tetap + Perbaiki Playback | Opsi B: Aset Tetap + Audio Processing & Layering + Perbaiki Playback | Opsi C: Ganti Sebagian Aset Gameplay + Perbaiki Playback |
|---|---|---|---|
| **Cakupan perubahan** | Hanya kode (`PhysicsEngine` event metadata, `MatchSession`, `AudioManager`: micro-stagger, kurva dinamika, cooldown jaw, panning). | Kode Opsi A + pengolahan ulang offline dari pustaka CC0 yang sudah ada (buang blip 95 ms, tambah early-reflection ruang/meja, bodi cue 380 Hz, ratakan `wall_3`, layering pocket `roll + drop` 0,28 s, ekspor mono). | Kode Opsi A + mengganti aset inti (`ball_shoot`, `ball_collide_ball`, dan/atau `ball_dropped_in_hole`) dengan rekaman biliar CC0 baru yang memiliki peluruhan ruangan asli dan variasi intensitas soft/hard. |
| **Masalah yang diselesaikan** | Memperbaiki ritme break (`-4,6 dB` peak clip), pantulan jaw `32 ms`, rentang dinamika soft-vs-hard, dan stereo panning (jika dikonversi mono). | Menyelesaikan **seluruh** masalah playback Opsi A **sekaligus** menghapus blip hantu 95 ms, celah `-138 dB` pocket, ketimpangan `wall_3`, dan kekeringan hard-gate 25 ms. | Menyelesaikan seluruh masalah Opsi B dengan timbre alami rekaman asli (tanpa bergantung pada EQ/reverb sintetis untuk bodi pukulan dan variasi tumbukan). |
| **Keterbatasan tersisa** | **Masih terasa kering & klik ganda:** Blip hantu `95 ms` tetap muncul (terlihat di plot `native_break_and_pocket_ab.png` panel 2), pocket tetap berupa 4 klik terputus, dan `ball_shoot` tetap tipis. | Variasi dasar `ball_collide_ball_1..5` berasal dari korelasi sumber yang serupa (`xcorr 0,67-0,96`), sehingga karakter dasar klik fenoliknya tetap turunan paket yang sama. | Membutuhkan pencarian, kurasi, verifikasi lisensi CC0 baru, pemrosesan ulang, dan pembaruan `assets/audio/LICENSES.md`. |
| **Risiko kode, performa & fisika** | Sangat rendah: 0 perubahan fisika/aturan, antrean micro-stagger dan `setPosition()` sangat ringan di SFML 2.4.2. | Sangat rendah: seluruh DSP (pembersihan blip, EQ, early-reflection, layering pocket, mono) dilakukan offline; runtime tetap murni SFML `sf::Sound` dengan beban CPU hampir identik. | Rendah secara kode, tetapi risiko waktu dan konsistensi karakter antar paket berbeda lebih tinggi. |
| **Rekomendasi** | Belum cukup untuk mengatasi keluhan "kaku dan kurang smooth" secara menyeluruh. | **Rekomendasi Utama (Tahap 1):** Lonjakan kualitas terbesar dengan biaya dan risiko terendah serta tetap memakai pustaka CC0 yang sudah disetujui. | **Opsi Cadangan (Tahap 2 jika perlu):** Hanya dipilih jika setelah uji dengar kandidat Opsi B, karakter dasar `cue hit` atau `ball-ball` masih dirasa kurang organik. |

---

## 5. Lokasi Evidence dan Kandidat Uji Dengar A/B

Seluruh berkas pengujian terpisah di `build/audio_investigation/` (tidak menyentuh aset atau kode produksi):

- **Rekaman keluaran native SFML/OpenAL Soft (kondisi produksi saat ini):**
  - `build/audio_investigation/recordings/native_openal_break_8ball_pcm16.wav` (16-bit PCM siap putar; versi 32-bit float mentah menunjukkan puncak `+4,64 dBFS` pada `native_openal_break_8ball.wav`).
- **Plot diagnostik waveform & spektrogram:**
  - `build/audio_investigation/plots/gameplay_sfx_forensics.png` (menunjukkan hard noise gate, blip hantu `0,10 s` pada `ball_shoot`, dan 4 bar terputus pada `ball_dropped_in_hole.wav`).
  - `build/audio_investigation/plots/native_break_and_pocket_ab.png` (membandingkan rekaman native OpenAL yang clip `+4,64 dBFS` vs Opsi A vs Opsi B serta keselarasan pocket `0,28 s`).
- **Telemetri 10 skenario:** `build/audio_investigation/telemetry/*.csv`.
- **Kandidat uji dengar A/B (seluruh pasangan `baseline` vs `optionA` vs `optionB` sudah disamakan integrated RMS-nya tepat `±0,00 dB`, 0 clipping):**
  1. `build/audio_investigation/ab_candidates/AB_01_Dynamics_Shots_{baseline,optionA,optionB}.wav` (pukulan 12%, 50%, 100%, benturan 2 bola pelan & cepat).
  2. `build/audio_investigation/ab_candidates/AB_02_Break_8Ball_{baseline,optionA,optionB}.wav` (break 8-Ball penuh).
  3. `build/audio_investigation/ab_candidates/AB_03_JawRattle_Cushion_{baseline,optionA,optionB}.wav` (pantulan jaw ganda `32 ms` + bank cushion).
  4. `build/audio_investigation/ab_candidates/AB_04_Pocket_Slow_vs_Fast_{baseline,optionA,optionB}.wav` (bola masuk pocket pelan vs kencang).
- **Preview SFX individual (Saat ini vs Opsi B):** `build/audio_investigation/ab_candidates/sfx_preview/` (`01_cue`, `02_ball`, `03_wall3`, `04_pocket`).

---

## 6. Rekomendasi Implementasi & Urutan Perbaikan (Menunggu Persetujuan)

Disarankan menjalankan **Opsi B** dengan urutan perubahan kecil yang terisolasi dan mudah diuji:

1. **Uji dengar kandidat A/B oleh pengguna:** Dengarkan 4 paket `AB_01` sampai `AB_04` beserta `sfx_preview/` menggunakan headset untuk memastikan apakah Opsi B sudah memenuhi standar naturalitas, atau apakah ada satu kategori (misalnya `ball_shoot` atau `ball_collide_ball`) yang perlu dilanjutkan ke Opsi C.
2. **Pembaruan pipeline aset offline (`prepare_audio.py` -> `assets/audio/sfx/`):**
   - Buang artefak blip `95 ms`, terapkan EQ bodi kayu cue (`380 Hz`), ratakan `wall_3`, tambahkan early-reflection ruang/meja ringan (`~160 ms`), rangkai pocket 2-tahap (`roll + drop + settle` selaras `0,28 s`), dan ekspor SFX gameplay sebagai **1-kanal mono 16-bit PCM**.
   - Pertahankan BGM dan SFX UI tanpa perubahan.
3. **Penyempurnaan metadata event observasional (`PhysicsEngine` & `MatchSession`, tanpa mengubah kalkulasi fisika):**
   - Sertakan `substepOffsetSeconds` dan koordinat `posX` pada `CollisionSoundEvent`, sertakan `entrySpeed` dan `posX` saat memicu `BALL_POCKETED`.
   - Sesuaikan `cushionCooldownSeconds` (`55 ms -> 20 ms`), `ballPairCooldownSeconds` (`45 ms -> 18 ms`), dan rentang kecepatan suara (`maxBallSoundSpeed = 1450`, `maxCushionSoundSpeed = 1350`).
4. **Penyempurnaan playback di `AudioManager`:**
   - Tambahkan antrean micro-stagger sederhana (maks `~18 ms`) yang diproses pada `AudioManager::update(deltaTime)` untuk benturan break dalam satu frame, tanpa membuang tumbukan valid oleh `WEAK_COLLISION_STAGGER`.
   - Perbarui kurva intensitas psikoakustik (`x^1.25..1.35`), aktifkan stereo panning halus via `sf::Sound::setPosition(panX, 0, -z)` (lebar `±45%`), naikkan batas suara `BALL_COLLISION` ke `8` (dengan perlindungan tidak mencuri slot berusia `< 25 ms`), dan pertahankan proteksi headroom polifoni agar mix break tetap di bawah `0 dBFS`.
5. **Verifikasi ulang penuh:** Jalankan kembali seluruh build Release/Debug/C++11, regression test Minggu 13, `week14_audio_tests` (termasuk determinisme fisika bit-for-bit Audio ON vs OFF), rekaman ulang native OpenAL Soft untuk memastikan `0` clipping pada break, serta uji dengar final oleh pengguna.
