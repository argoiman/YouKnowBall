# Lisensi Aset Audio YouKnowBall

Dokumen ini mencatat sumber, pembuat asli, dan status lisensi seluruh aset audio yang disertakan di folder `assets/audio/`.

## 1. Efek Suara (SFX)

- **Paket sumber:** Pool And Billiards SFX
- **Pembuat asli:** Suraj Kispotta
- **Tautan sumber:** https://papapleygames.itch.io/pool-and-billiards
- **Lisensi:** CC0 1.0 Universal (Public Domain Dedication), sesuai berkas `License.txt.txt` pada paket sumber. Atribusi tidak diwajibkan, namun kredit tetap dicantumkan untuk menghargai pembuat asli.
- **File yang digunakan di `assets/audio/sfx/` (diolah secara deterministik melalui `scripts/prepare_audio.py` tanpa mengubah berkas asli Audio Library):**
  - Gameplay SFX (WAV PCM 16-bit 44,1 kHz **mono** untuk spatial panning SFML 2.4.2 / OpenAL, pembersihan blip noise-gate 95 ms, early-reflection ruang/meja singkat, dan kalibrasi headroom):
    - `ball_shoot_1.wav` sampai `ball_shoot_4.wav`, serta `ball_shoot_soft_1.wav` dan `ball_shoot_soft_2.wav` (lapisan pukulan pelan)
    - `ball_collide_ball_1.wav` sampai `ball_collide_ball_5.wav`, serta `ball_collide_ball_soft_1.wav` dan `ball_collide_ball_soft_2.wav` (lapisan benturan pelan)
    - `ball_collide_wall_1.wav` sampai `ball_collide_wall_3.wav`
    - `ball_dropped_in_hole.wav` dan `ball_dropped_in_hole_soft.wav` (layering `ball_roll_in_hole.wav` + `ball_dropped_in_hole.wav` selaras animasi pocket 0,28 dtk)
    - `ball_roll_felt.wav` (loop seamless 3,20 dtk mono hasil perpaduan komponen getaran slate terfilter dari `ball_roll_in_hole.wav` dan tekstur kain wol deterministik)
  - UI & giliran SFX (WAV PCM 16-bit 44,1 kHz stereo centered, dipertahankan tanpa perubahan):
    - `menu_click_button.wav`
    - `player_turn.wav`
    - `ui_change_1.wav` dan `ui_change_2.wav`

## 2. Musik Latar (BGM)

- **Main Menu Theme (`assets/audio/music/main_menu.ogg`)**
  - **File asal di Audio Library:** `07_bgm_loops/lofi_retro_ps1/lofi_retro_ps1_distant_skyline_city_lights_01.wav`
  - **Judul berkas asli (berdasarkan `MANIFEST.csv`):** `Week 18 - Distant Skyline CITY LIGHTS.ogg`
  - **Pembuat asli (berdasarkan `MANIFEST.csv`):** Abstraction (Tallbeard Studios)
  - **Tautan sumber:** https://tallbeard.itch.io/music-loop-bundle
  - **Lisensi tercatat di `MANIFEST.csv`:** CC0 1.0 (atribusi tidak diwajibkan)
  - **Pengolahan:** Penyambungan halus 6 ms pada batas loop dan penyandian tunggal ke OGG Vorbis (`-q:a 6`).

- **Gameplay BGM (`assets/audio/music/gameplay.ogg`)**
  - **File asal di Audio Library:** `07_bgm_loops/curious_science_explainer/curious_science_explainer_batteries_not_included_01.wav`
  - **Judul berkas asli (berdasarkan `MANIFEST.csv`):** `Week 28 - Batteries Not Included AA.ogg`
  - **Pembuat asli (berdasarkan `MANIFEST.csv`):** Abstraction (Tallbeard Studios)
  - **Tautan sumber:** https://tallbeard.itch.io/music-loop-bundle
  - **Lisensi tercatat di `MANIFEST.csv`:** CC0 1.0 (atribusi tidak diwajibkan)
  - **Pengolahan:** Penyambungan halus 4 ms pada batas loop dan penyandian tunggal ke OGG Vorbis (`-q:a 6`).

## Catatan Konfirmasi Sebelum Publikasi GitHub

- Informasi pembuat dan lisensi kedua BGM diambil langsung dari catatan lokal `MANIFEST.csv` di Audio Library. Sebelum repositori dipublikasikan secara terbuka di GitHub, tim disarankan melakukan pemeriksaan ulang singkat pada halaman sumber resmi Tallbeard Studios untuk memastikan ketentuan lisensi terbaru tetap sesuai.
