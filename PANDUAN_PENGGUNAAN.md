# Panduan Penggunaan NBT Editor

Versi aplikasi: **1.7.35**.
Nama paket: `com.nbteditor`. Semua data diproses **di perangkat saja**, tanpa akses jaringan.

---

## 1. Memulai

1. Pasang `out/NBTEditor.apk`, lalu buka **NBT Editor**.
2. Layar utama menampilkan daftar **Minecraft Worlds** yang tersimpan di penyimpanan privat aplikasi
   (`Android/data/com.nbteditor/files/worlds`).
3. Tombol **M** di kanan atas = menu utama. Di **Show Map**, tombol **=** / gestur kiri = laci navigasi peta.
4. Tombol **+** di kanan bawah = import `.mcworld` lewat pengelola file sistem (SAF).

---

## 2. Menu utama (tombol M)

| Menu | Fungsi |
|---|---|
| **Open NBT file** | Membuka file `.dat` / `.nbt` / `.mcstructure` / `.snbt` lewat SAF |
| **New NBT file** | Membuat dokumen root compound kosong |
| **Minecraft worlds** | Kembali ke daftar world |
| **Import .mcworld** | Mengimpor world dari `.mcworld` / `.mctemplate` / `.mcaddon` / `.zip` lewat SAF |
| **Use dark theme / Use light theme** | Mengganti tema (toast konfirmasi muncul) |
| **Help & About** | Informasi versi, referensi, dan ringkasan fitur |

---

## 3. Mengelola world

### 3.1 Import world
- Tekan **+** (atau **M → Import .mcworld**).
- Pengelola file sistem (DocumentsUI) akan terbuka. Pilih file `.mcworld`.
- World hasil import diberi nama unik bila sudah ada world dengan nama sama, misalnya `H-S_1`,
  sehingga world lama tidak tertimpa.

### 3.2 Membuat flat world
- Di daftar world, tekan tombol **N** (kanan bawah).
- Atur:
  - **Biome** — membuka **Pick a biome**: daftar biome lengkap yang bisa digulir + **cari**, id biome
    asli. (Sebelumnya tombol memutar daftar pendek.)
  - **Prevent Slimes from Spawning** — menambah lapisan **air** di bawah agar slime tidak spawn
    (sama seperti referensi). Bukan menambahkan bedrock.
  - **Flat World Layers** — daftar ditampilkan dari atas ke bawah. Tekan baris untuk mengatur
    ketebalan, geser **^** / **v** untuk mengubah urutan, dan hapus layer bila perlu. Saat menulis
    `FlatWorldLayers`, urutan disimpan **bottom→top** (sesuai Minecraft & referensi).
  - **Add layer** — buka pemilih blok, pilih blok apa saja, ditambahkan ketebalan 1 di atas.
    Ketebalan tiap lapisan integer ≥1; **total maksimal 384**.
- Urutan bawah→atas di dunia: bedrock dulu, lalu lapisan berikutnya, grass/top paling atas.
- Tekan **OK** di kanan atas.
- World baru dibuat sebagai `CustomFlatWorld`, atau `CustomFlatWorld_1`, `_2`, … bila nama itu
  sudah dipakai. World lama **tidak akan ditimpa**.

### 3.3 Opsi world
Tekan salah satu kartu world untuk membuka menu:

| Opsi | Fungsi |
|---|---|
| **Edit** | Membuka peta world, lalu dari situ masuk ke editor NBT |
| **Export .mcworld** | Menyusun zip world dan menyimpannya ke `/sdcard/Download/<nama>.mcworld` |
| **Open in Minecraft** | Membuka world langsung di Minecraft Bedrock (lihat §6) |
| **Delete World** | Menghapus world (ada konfirmasi; tidak bisa dibatalkan setelahnya) |
| **CLOSE** | Menutup menu |

Tombol **E** di daftar world = jalan pintas Export; tombol **N** = flat world baru.

---

## 4. Show Map (peta world)

Dibuka lewat **Edit** pada world, atau **M → Show Map** di dalam world.

- **Geser peta** — seret jari untuk menggeser tampilan; koordinat blok dan chunk dihitung ulang secara presisi.
- **Zoom** — cubit dengan dua jari (pinch). Rentang zoom 20 %–100 %, awal 50 %. Fokus zoom
  mengikuti titik tengah jari, sehingga blok yang disentuh tetap berada di posisinya.
- **Tap pada peta** — membuka dialog **Coords(x, z) Chunk(cx, cz)** dengan aksi:
  - **BEGIN SEL** — mulai seleksi area.
  - **ENTITIES** — melihat daftar entity di chunk tersebut.
  - **CANCEL** — menutup dialog.
- **Marker entity** — ikon PNG (mob/player) ditampilkan di posisi blok aslinya. Villager, villager_v2,
  semua mob pasif dan hostil kini ikut ditampilkan. Bila beberapa entity berada di blok yang sama,
  muncul **badge angka** di pojok ikon; tekan area itu untuk melihat daftar lengkapnya.
- **Tap marker** — bila hanya satu entity, editor NBT-nya langsung terbuka. Bila beberapa entity
  menumpuk, akan muncul daftar pilihan (bukan hanya entity pertama).
- **ENTITIES** — menampilkan **semua** entity pada chunk yang disentuh (tanpa batas 8 baris),
  dapat digulir, urut berdasarkan identifier dan posisi. Daftar opsi panjang selalu bisa digulir.
- **Marker spawn** — mengikuti `SpawnX` / `SpawnZ` dari `level.dat`, bukan Titik (0,0).
- **Laci navigasi** — geser dari tepi kiri (mulai sekitar 55 dp dari tepi; pada Infinix jangan
  mulai tepat di pinggir karena akan kena gesture BACK sistem) atau tekan tombol **=** di kanan atas.
  Berisi:
  - Show Map
  - World NBT, Singleplayer NBT (`~local_player`), Multiplayer NBT
  - Change World
  - Advanced: Overworld NBT, Nether NBT, The End NBT, BiomeData NBT, Portals NBT,
    Autonomous Entities NBT, Open Custom NBT

Memilih salah satu file NBT akan membuka **Tree Editor**.

**Multiplayer NBT** menampilkan dialog daftar pemain dari kunci `player_server_*` (ID/XUID).
Tap salah satu ID untuk membuka NBT pemain tersebut di Tree Editor; daftar bisa digulir bila
banyak pemain. Tombol **CANCEL** menutup dialog. Ini menggantikan perilaku lama yang hanya
menampilkan toast "Players: N" tanpa daftar yang bisa dipilih.

---

## 5. Tree Editor

Editor hierarkis satu tampilan (tidak berpindah halaman saat membuka cabang).

### 5.1 Navigasi struktur
- Baris dengan ikon **+** / **–** di kiri = container (Compound/List/Array).
  - Tekan untuk **membuka / menutup cabang di tempat**. Scroll tidak di-reset.
  - Beberapa cabang bisa dibuka bersamaan.
- Anak muncul tepat di bawah induknya dengan indentasi dan garis panduan.
- **Breadcrumb** di atas (misalnya `root > Armor > <unnamed> > Damage`) mengikuti seleksi.
  Tekan salah satu bagian breadcrumb untuk fokus ke node itu. Tombol **Go to root** di menu M
  kembali ke akar dokumen.
- Array besar dibatasi **2000 elemen per halaman**; tombol **"Show more elements"** memuat
  2000 elemen berikutnya.

### 5.2 Mengedit nilai
- Tekan baris bertipe scalar → dialog **Edit** muncul di atas tree.
- Tekan kolom nilai → **keyboard bawaan perangkat** tampil (tidak ada keyboard khusus).
- **Kursor teks berkedip** di akhir nilai yang sedang diketik, sehingga jelas di mana teks akan masuk.
- Ketik nilai lalu tekan **SAVE**, atau **CANCEL** untuk membatalkan.
- Nilai teks panjang/ multi-baris otomatis dibungkus (wrap), tidak terpotong.
- Status `*` di judul dan tulisan `unsaved` menandakan perubahan belum disimpan.

### 5.3 Menu M di Tree Editor
| Menu | Fungsi |
|---|---|
| **Undo / Redo** | Membatalkan / mengulangi edit (maksimal 200 langkah) |
| **Search keys** | Mencari kunci NBT di seluruh dokumen; tombol **Find** dan **X** |
| **Add tag** | Menambah tag (12+ tipe: Byte, Short, Int, Long, Float, Double, Byte[], Int[], Long[], String, List, Compound, Array) |
| **Paste tag** | Muncul setelah ada tag yang disalin; menempel ke baris terpilih: Compound, List, Byte[]/Int[]/Long[] |
| **Save** | Menyimpan ke path saat ini; untuk dokumen baru membuka **Save as…** transactional, bukan menulis diam-diam ke Download |
| **Save as…** | Memilih folder/file tujuan lewat browser internal |
| **Go to root** | Fokus ke akar dokumen |
| **Help & About** | Bantuan |

Tombol **S** mengambang = jalan pintas Save; tombol **+** = jalan pintas Add tag.

### 5.4 Menu long-press pada baris
Tekan lama sebuah baris → dialog **Tag options**:

| Opsi | Fungsi |
|---|---|
| **Edit** | Ubah nilai (scalar) atau elemen array |
| **Expand / Collapse** | Buka/tutup cabang |
| **Rename** | Dialog **Rename** dengan field "New name" + keyboard perangkat (hanya untuk tag di dalam Compound) |
| **Copy** | Menyalin tag ke clipboard internal; pada elemen array `[i]` menyalin **nilai** elemen itu |
| **Paste here** | Muncul setelah ada isi clipboard **dan** baris yang ditekan bisa menerimanya; menempel tepat ke baris itu |
| **Remove** | Konfirmasi hapus tag |

Catatan paste:
- **Compound** → tag ditempel sebagai anak baru dengan nama sama seperti aslinya. Nama ganda
  di Compound yang sama ditolak dengan pesan jelas.
- **List** → tag ditempel sebagai elemen baru **tanpa nama** (elemen List memang tanpa nama di
  format NBT). Tipe elemen harus sama dengan tipe List; List kosong otomatis mengikuti tipe yang
  ditempel. Kalau tipenya tidak cocok, opsi **Paste here** tidak muncul.
- **Byte[] / Int[] / Long[]** → satu nilai integer ditambahkan di akhir array. Nilai harus
  masuk rentang array (mis. Byte harus −128..127), kalau tidak ditolak dengan pesan jelas.
- Elemen baru selalu **ditambahkan di akhir**, perilakunya sama seperti **Add tag**.
- **Paste here** tidak mengubah tap biasa: tap tetap expand/collapse atau membuka editor nilai.
  Caranya lewat **long-press → Paste here**.
- Nama tag harus unik di dalam Compound; aplikasi menolak duplikat dengan pesan jelas.

### 5.5 Tombol BACK
- Jika ada perubahan belum disimpan (atau sedang mengedit nilai/nama), muncul **Unsaved changes**:
  - **Save** = commit nilai/nama yang sedang diedit, simpan dokumen, lalu lanjut.
  - **Discard** = buang perubahan secara eksplisit lalu lanjut.
  - **Cancel** = kembali ke editor dengan nilai, kursor, keyboard, dan dialog semula.
- Jika tidak ada perubahan, BACK langsung kembali ke layar sebelumnya.

---

## 6. Open in Minecraft (Bedrock)

1. Di daftar world, tekan kartu world → **Open in Minecraft**.
2. Aplikasi menyusun file `.mcworld` sementara di **cache privat aplikasi**
   (`cache/mcworld/<nama>.mcworld`), **bukan** di `/sdcard/Download`.
3. File dibagikan ke `com.mojang.minecraftpe` melalui `content://` Uri dengan izin baca sementara.
4. Minecraft akan membuka layar import world. Tunggu hingga proses selesai di Minecraft.

Catatan penting:
- Izin dibutuhkan agar Minecraft bisa membaca Uri; aplikasi sudah memberi
  `FLAG_GRANT_READ_URI_PERMISSION` dan grant eksplisit.
- Jika Minecraft tidak terpasang, muncul pesan **"Minecraft is not installed on this device."**
- Nama world di Minecraft bisa berbeda (misalnya `H-S` menjadi `H-2`) bila nama sudah dipakai
  oleh world lain — **selalu periksa daftar world di Minecraft** setelah importing, bukan hanya nama.
- File sementara dihapus saat operasi berikutnya; tidak ada file permanen yang ditinggalkan di
  penyimpanan bersama.

---

## 7. Tema, bantuan, dan perilaku umum

- **M → Use dark theme / Use light theme** mengganti tema seluruh aplikasi.
- **M → Help & About** menampilkan versi, referensi MineTuner+ 2.2.3, dan ringkasan fitur.
- Semua teks panjang (dialog, toast, progres, empty state) dibungkus agar tetap terbaca di layar
  sempit seperti Infinix X6528B (720×1612).
- Aplikasi tahan rotasi layar, background/foreground, dan cold start berulang.

---

## 8. Tips untuk perangkat Infinix (X6528B)

- **Drawer peta**: geser dari sekitar 55 dp dari tepi kiri. Menggeser dari x=0–40 dp memicu
  gesture BACK sistem Android, bukan drawer aplikasi. Alternatif: tombol **=** di kanan atas peta.
- **Keyboard**: aplikasi memakai keyboard bawaan perangkat. Pastikan keyboard aktif dengan mengetuk
  kolom input yang bersangkutan.
- **USB debugging untuk pengujian**: bila perangkat statusnya `unauthorized`, buka kunci layar dan
  setujui dialog "Allow USB debugging", atau **Revoke USB debugging authorizations** lalu colok
  ulang kabel.
- Hemat daya (Hiber) kadang mem-freeze aplikasi saat background; buka kembali dari launcher seperti
  biasa, tanpa kehilangan data tersimpan.

---

## 9. Ringkasan alur cepat

```
Home / Minecraft Worlds
 ├─ + / M→Import .mcworld  → SAF → world masuk ke daftar
 ├─ N → buat flat world    → atur biome/lapisan → OK
 └─ tap world
     ├─ Edit      → Show Map → M/= → Singleplayer NBT → Tree Editor
     │                          └─ tap/expand/edit/search/add/rename/copy/paste/remove/undo/redo/save
     ├─ Export .mcworld     → /sdcard/Download/<nama>.mcworld
     ├─ Open in Minecraft   → MCPE import (tanpa file permanen di Download)
     └─ Delete World        → konfirmasi
```
