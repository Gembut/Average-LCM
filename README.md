# Average-Based Least Cost Method (AVG-LCM)

**Modifikasi Least Cost Method untuk Penyelesaian Transportation Problem**

Kelompok 10 — Operations Research

Muhammad Daffa Nurrahman (5025231208)
Muhammad Rafi Budiman (5025231297)

---

## 1. Deskripsi Proyek

Transportation Problem (TP) adalah permasalahan optimasi yang menentukan distribusi barang dari sejumlah sumber (*supply*) menuju sejumlah tujuan (*demand*) dengan total biaya transportasi seminimal mungkin.

**Least Cost Method (LCM)** menyelesaikan TP dengan memilih sel berbiaya terkecil pada setiap iterasi. Cara ini sederhana dan cepat, tetapi LCM menilai sebuah sel hanya dari angka biayanya sendiri, tanpa membandingkannya dengan biaya lain di baris dan kolom yang sama. Akibatnya LCM tidak dapat membedakan dua situasi yang sangat berbeda: biaya 8 pada baris yang sel lainnya bernilai 9 dan 10 hampir tidak lebih murah dari alternatifnya, sedangkan biaya 8 pada baris yang sel lainnya bernilai 20 dan 30 adalah satu-satunya jalan keluar yang terjangkau dari sumber itu. Bagi LCM keduanya identik.

Proyek ini mengusulkan **Average-Based Least Cost Method (AVG-LCM)**, modifikasi LCM yang memberi skor pada setiap sel berdasarkan biaya aslinya **dikurangi** rata-rata biaya baris dan kolomnya. Dengan begitu pemilihan sel mempertimbangkan seberapa murah sebuah sel *relatif terhadap alternatif yang masih tersedia*, bukan sekadar murah secara absolut.

### Ruang lingkup

| Aspek | Keterangan |
| --- | --- |
| Jenis masalah | Balanced Transportation Problem (total supply = total demand) |
| Keluaran | Initial Basic Feasible Solution (IBFS) |
| Unbalanced TP | **Belum didukung implementasi saat ini** — program berhenti dengan pesan `imbalance`. Lihat [Keterbatasan](#7-keterbatasan). |
| Parameter | α, default 2.0 |

---

## 2. Metode AVG-LCM

### 2.1 Perbedaan LCM dan AVG-LCM

Tabel ini disusun per **titik keputusan**, yaitu momen di mana algoritma harus memilih.

| Titik keputusan | LCM | AVG-LCM |
| --- | --- | --- |
| Dasar pemilihan sel | Biaya asli sel (`Cij`) terkecil | Skor (`Score_ij`) terkecil |
| Informasi yang dipakai | Biaya sel itu sendiri | Biaya sel + rata-rata biaya baris + rata-rata biaya kolom |
| Perhitungan ulang tiap iterasi | Tidak ada | Rata-rata baris dan kolom dihitung ulang, **hanya atas sel yang masih aktif** |
| Jika beberapa sel bernilai sama | Tidak ditangani — sel pertama yang dipindai yang diambil | Ditangani 4 tingkat tie-breaker (lihat [2.3](#23-aturan-pemilihan-dan-tie-breaker)) |
| Parameter pengatur | Tidak ada | α, dengan α = 0 membuat AVG-LCM identik dengan LCM |
| Jumlah alokasi | `min(supply, demand)` | `min(supply, demand)` — sama |
| Perhitungan total biaya | Memakai biaya asli `Cij` | Memakai biaya asli `Cij` — skor hanya untuk memilih, bukan untuk menghitung |

Baris terakhir penting dan sering disalahpahami: **skor hanya dipakai untuk memilih sel.** Total biaya tetap dihitung dari biaya asli.

### 2.2 Rumus AVG-LCM

![Formula](asset/rumus.png)

Dalam bentuk teks:

```
Score_ij = Cij − α × ( ( Cavg_i + Cavg_j ) / 2 )
```

| Simbol | Arti |
| --- | --- |
| `Cij` | Biaya asli pada sel (i, j) |
| `Cavg_i` | Rata-rata biaya baris i, dihitung **hanya atas sel aktif** di baris itu |
| `Cavg_j` | Rata-rata biaya kolom j, dihitung **hanya atas sel aktif** di kolom itu |
| `α` | Pengatur seberapa besar pengaruh rata-rata terhadap pemilihan sel |

Nilai Score **bisa negatif**, dan itu normal. Sel dengan skor paling kecil (paling negatif) adalah sel yang paling murah relatif terhadap lingkungannya.

#### Pengaruh α

| α | Efek |
| --- | --- |
| 0 | Tidak ada koreksi. Score = `Cij`, sehingga AVG-LCM identik dengan LCM. |
| 1 | Koreksi penuh sesuai rata-rata gabungan baris dan kolom. |
| > 1 | Pengaruh rata-rata diperkuat relatif terhadap biaya absolut. |

Berdasarkan hasil benchmark (lihat [5.3](#53-perbandingan-parameter-alpha)), **α = 2** digunakan sebagai konfigurasi utama.

#### Catatan: kenapa α = 2 istimewa

Pada α = 2, suku `α/2` menjadi 1 dan rumusnya menyederhana:

```
Score_ij = Cij − ( Cavg_i + Cavg_j )
```

Bentuk ini sejajar dengan *reduced cost* pada metode MODI, yaitu `Cij − u_i − v_j`, dengan `u_i` dan `v_j` adalah potensial dual baris dan kolom. AVG-LCM pada α = 2 memakai rata-rata baris dan kolom sebagai **pengganti murah** bagi potensial dual tersebut, dan memilih sel dengan reduced cost semu paling negatif — persis arah yang dicari MODI ketika memperbaiki solusi.

Ini **bukan kesetaraan matematis**, karena rata-rata bukan potensial dual yang sesungguhnya. Namun kemiripan bentuk ini memberi penjelasan kenapa α = 2 unggul secara empiris, dan menjadikan pemilihan α = 2 lebih dari sekadar hasil pencarian angka.

### 2.3 Aturan pemilihan dan tie-breaker

**Aturan pemilihan:** pilih sel aktif dengan `Score_ij` terkecil.

**Tie-breaker**, dipakai berurutan hanya jika terjadi seri:

1. Biaya asli `Cij` terkecil.
2. Jika masih seri, sel yang dapat menerima alokasi terbesar, yaitu `min(Si, Dj)` terbesar.
3. Jika masih seri, indeks baris `i` terkecil.
4. Jika masih seri, indeks kolom `j` terkecil.

Tie-breaker 3 dan 4 terpenuhi secara otomatis oleh urutan pemindaian *row-major* pada implementasi.

Tanpa aturan ini, dua sel berskor sama akan dipilih berdasarkan urutan pemindaian saja, dan hasil akhirnya bisa berubah hanya karena matriksnya ditulis ulang dengan urutan baris berbeda. Tie-breaker inilah yang membuat AVG-LCM **deterministik**.

---

## 3. Langkah-Langkah Algoritma

```
Langkah 1  Baca matriks biaya, supply, dan demand. Tetapkan nilai α.
           Pastikan total supply = total demand.

Langkah 2  Tandai semua baris dan kolom sebagai aktif.

Langkah 3  Hitung Cavg_i untuk setiap baris aktif, atas sel aktif saja.

Langkah 4  Hitung Cavg_j untuk setiap kolom aktif, atas sel aktif saja.

Langkah 5  Hitung Score_ij untuk setiap sel aktif.

Langkah 6  Pilih sel dengan Score terkecil. Jika seri, terapkan
           tie-breaker 1-4 secara berurutan.

Langkah 7  Alokasikan Xij = min(Si, Dj) pada sel terpilih.

Langkah 8  Kurangi Si dan Dj sebesar Xij. Nonaktifkan baris i jika
           Si habis, dan kolom j jika Dj terpenuhi.

Langkah 9  Jika masih ada supply atau demand yang belum terpenuhi,
           kembali ke Langkah 3. Jika tidak, lanjut ke Langkah 10.

Langkah 10 Hitung total biaya transportasi dari biaya asli:
           TTC = Σ Σ Cij × Xij
```

Dua hal yang menentukan dan mudah terlewat:

- **Rata-rata dihitung ulang setiap iterasi** (Langkah 3 dan 4 ada di dalam loop, bukan di luar). Setelah sebuah baris atau kolom dinonaktifkan, rata-rata berubah, dan di situlah sebagian besar keunggulan AVG-LCM berasal.
- **Rata-rata hanya atas sel aktif.** Sel pada baris atau kolom yang sudah dicoret tidak ikut dihitung.

### 3.1 Flowchart

![flowchart](asset/flowchart_avg-lcm.png)

---

## 4. Contoh Perbandingan LCM vs AVG-LCM

Pengujian menggunakan Transportation Problem berukuran 3 × 3 dengan α = 2.

### 4.1 Data Transportation Problem

| Sumber | D1 | D2 | D3 | Supply |
|---|---:|---:|---:|---:|
| S1 | 15 | 7 | 25 | 12 |
| S2 | 8 | 12 | 14 | 17 |
| S3 | 17 | 19 | 21 | 7 |
| **Demand** | **12** | **10** | **14** | |

Total supply = 36 dan total demand = 36, sehingga permasalahan termasuk *balanced Transportation Problem*.

### 4.2 Hasil Perhitungan LCM dan AVG-LCM

![Hasil Perbandingan LCM dan AVG-LCM](asset/perbandingan_lcm_avg_lcm.jpg)

LCM memilih sel berdasarkan biaya terkecil, AVG-LCM berdasarkan skor. Pada iterasi pertama keduanya memilih sel S1–D2 dengan alokasi 10 unit. Perbedaan mulai terjadi pada iterasi kedua.

#### Titik pemisahnya ada di iterasi 2

| | LCM | AVG-LCM |
| --- | --- | --- |
| Sel terpilih | S2–D1 | S1–D1 |
| Biaya asli sel | 8 | 15 |
| Skor | — | −18.33 |

AVG-LCM memilih sel yang biayanya **hampir dua kali lipat**. Secara lokal itu terlihat salah, tetapi pada titik itu S1 tinggal menyisakan 2 unit dan hanya punya dua jalan keluar: biaya 15 ke D1, atau biaya 25 ke D3. Rata-rata baris S1 saat itu 20.00, jauh di atas rata-rata baris lain, sehingga skornya menjadi paling negatif. Dengan mengambil 15 sekarang, 2 unit terakhir tidak terpaksa lewat 25 di akhir.

Inilah yang dilewatkan LCM: biaya 8 pada S2 memang murah, tetapi S2 masih punya banyak alternatif murah, sedangkan S1 tidak.

#### Tie-breaker aktif dua kali

Contoh ini kebetulan memicu tie-breaker, sehingga sekaligus menunjukkan aturan di [2.3](#23-aturan-pemilihan-dan-tie-breaker) bekerja:

| Iterasi | Sel yang seri | Skor | Tie-breaker | Terpilih |
| --- | --- | ---: | --- | --- |
| 3 | S2–D1 dan S3–D3 | −15.50 | Aturan 1 — biaya asli 8 vs 21 | S2–D1 |
| 4 | S2–D3 dan S3–D3 | −17.50 | Aturan 1 — biaya asli 14 vs 21 | S2–D3 |

Tanpa tie-breaker, kedua iterasi ini akan bergantung pada urutan pemindaian.

### 4.3 Perbandingan Total Biaya

| Metode | Total Cost | Iterasi |
|---|---:|---:|
| LCM | 433 | 5 |
| **AVG-LCM (α = 2)** | **425** | **5** |
| Solusi optimal | 425 | — |

AVG-LCM menghasilkan total biaya **425**, lebih rendah dari LCM yang sebesar **433**, dengan selisih **8 satuan biaya atau 1,85%**.

**Nilai 425 adalah solusi optimal untuk kasus ini**, diverifikasi melalui enumerasi seluruh alokasi integer yang layak. Artinya pada contoh ini AVG-LCM tidak sekadar lebih baik dari LCM, tetapi langsung mencapai optimum sehingga tahap perbaikan (Stepping Stone atau MODI) tidak lagi diperlukan.

Kedua algoritma sama-sama membutuhkan lima iterasi, sehingga perbedaan hasil murni berasal dari urutan pemilihan sel.

---

## 5. Benchmark dengan Algoritma Lain

Benchmark menggunakan **69 testcase Transportation Problem** dengan membandingkan tujuh metode:

| Metode | Keterangan |
| --- | --- |
| LCM | Least Cost Method |
| VAM | Vogel's Approximation Method |
| **AVG-LCM** | **metode yang diusulkan** |
| SSM | Supply Selection Method |
| CSM | Cost-Supply Method |
| RBSM | Rihan–Bilqis–Saikhu Method |
| SAM | Supply Average Method |

### 5.1 Indikator Evaluasi

| Indikator | Definisi |
| --- | --- |
| **Optimal** | Jumlah testcase yang biayanya sama dengan solusi optimal referensi |
| **Optimality Gap** | Persentase selisih biaya terhadap biaya optimal. Semakin kecil semakin baik. |
| **Runtime** | Rata-rata waktu eksekusi, dalam milidetik |
| **Iterations** | Rata-rata jumlah iterasi. **Lihat catatan di [5.4](#54-catatan-pembacaan-hasil).** |

### 5.2 Hasil Benchmark (α = 2)

| Metode | Optimal / 69 | Optimal (%) | Avg Gap (%) | Avg Iter | Avg Time (ms) |
|---|---:|---:|---:|---:|---:|
| LCM | 14 | 20,29 | 6,7958 | 14,49 | 0,35386 |
| VAM | 36 | 52,17 | 3,6093 | 14,49 | 1,23644 |
| **AVG-LCM** | **55** | **79,71** | **0,7765** | 14,49 | 0,59425 |
| CSM | 44 | 63,77 | 2,4851 | 5,10 | 0,29014 |
| RBSM | 44 | 63,77 | 2,4851 | 5,10 | 0,29181 |
| SAM | 45 | 65,22 | 2,1895 | 5,06 | 0,29813 |
| SSM | 42 | 60,87 | 2,8085 | 5,19 | 0,27629 |

Seluruh 69 testcase berhasil diproses. AVG-LCM mencapai jumlah solusi optimal tertinggi dan optimality gap terendah di antara tujuh metode yang diuji.

### 5.3 Perbandingan Parameter Alpha

| Alpha | Solusi Optimal | Optimal (%) | Avg Gap (%) | Avg Time (ms) |
|---|---:|---:|---:|---:|
| 1,0 | 24/69 | 34,78 | 3,3973 | 0,60506 |
| 1,5 | 39/69 | 56,52 | 1,7368 | 0,59128 |
| **2,0** | **55/69** | **79,71** | **0,7765** | 0,59425 |
| 2,5 | 43/69 | 62,32 | 1,2833 | 0,67665 |

Kualitas solusi meningkat seiring kenaikan alpha dari 1,0 ke 2,0, lalu menurun pada 2,5. Dengan demikian α = 2 adalah konfigurasi terbaik pada dataset pengujian ini.

Perlu dicatat bahwa **AVG-LCM sudah mengungguli VAM (52,17%) sejak α = 1,5 (56,52%)**, sehingga keunggulannya tidak sepenuhnya bergantung pada pemilihan α yang tepat. Lihat juga [Keterbatasan](#7-keterbatasan) mengenai kalibrasi α.

### 5.4 Catatan pembacaan hasil

**Kolom Avg Iter tidak sebanding antar keluarga metode.** AVG-LCM, LCM, dan VAM termasuk keluarga yang mengalokasikan **satu sel per iterasi**, sehingga jumlah iterasinya mendekati jumlah sel basis. SSM, CSM, RBSM, dan SAM mengalokasikan **seluruh kolom sekaligus** pada pass awal, lalu beriterasi hanya untuk menyelesaikan *excess row*, sehingga angkanya jauh lebih kecil.

Angka 14,49 berbanding 5,10 karena itu **bukan** berarti AVG-LCM tiga kali lebih lambat. Ukuran yang sebanding adalah kolom runtime: AVG-LCM 0,594 ms berbanding SSM 0,276 ms dan VAM 1,236 ms. AVG-LCM kira-kira dua kali lebih lambat dari keluarga SSM dan dua kali lebih cepat dari VAM.

### 5.5 Dokumentasi Hasil Benchmark

![benchmark](asset/benchmark-dengan-algo-lain.png)

---

## 6. Cara Menjalankan

```bash
g++ -O2 -o avg_lcm main.cpp
./avg_lcm
```

Masukan yang diminta program, berurutan:

1. Jumlah sumber `n`
2. Jumlah tujuan `m`
3. Matriks biaya, `n × m` bilangan
4. Nilai supply, `n` bilangan
5. Nilai demand, `m` bilangan
6. Nilai alpha (default 2.0)

Program mencetak tabel biaya, tabel skor, dan keputusan pemilihan sel untuk setiap iterasi, lalu tabel alokasi akhir beserta total biaya dan jumlah iterasi.

Contoh masukan untuk kasus di [bagian 4](#4-contoh-perbandingan-lcm-vs-avg-lcm):

```
3
3
15 7 25
8 12 14
17 19 21
12 17 7
12 10 14
2.0
```

---

## 7. Keterbatasan

Tiga hal berikut perlu disebutkan apa adanya.

**TP tidak seimbang belum didukung.** Implementasi saat ini berhenti dengan pesan `imbalance` bila total supply tidak sama dengan total demand. Secara konsep AVG-LCM dapat menanganinya dengan menambahkan baris atau kolom dummy berbiaya nol, dan rumus Score tetap berlaku tanpa perubahan, tetapi hal ini belum diimplementasikan dan belum diuji.

**Nilai α dikalibrasi pada dataset yang sama dengan yang dipakai melaporkan hasil.** Nilai α = 2 dipilih berdasarkan perbandingan di [5.3](#53-perbandingan-parameter-alpha), yang dijalankan atas 69 testcase yang sama dengan yang dilaporkan di [5.2](#52-hasil-benchmark-α--2). Karena itu angka 79,71% berpotensi optimistis jika diterapkan pada dataset lain. Nilai pada α = 1,0; 1,5; dan 2,5 sengaja disertakan supaya pembaca dapat menilai sensitivitas metode terhadap parameter ini.

**Hasil berlaku pada dataset yang diuji.** AVG-LCM adalah heuristik dan tidak menjamin solusi optimal untuk seluruh Transportation Problem. Seperti seluruh metode IBFS lainnya, hasilnya tetap perlu diperbaiki dengan Stepping Stone atau MODI bila optimalitas harus dijamin.

---

## 8. Kesimpulan

Berdasarkan pengujian terhadap 69 testcase Transportation Problem, AVG-LCM dengan α = 2 menunjukkan performa terbaik dibandingkan LCM, VAM, CSM, RBSM, SAM, dan SSM, dengan **55 solusi optimal (79,71%)**, rata-rata optimality gap **0,7765%**, dan runtime **0,594 ms**.

Peningkatan ini berasal dari satu perubahan tunggal: sel tidak lagi dinilai dari biaya absolutnya, melainkan dari seberapa murah ia dibandingkan alternatif yang masih tersedia di baris dan kolomnya. Pada α = 2, skor tersebut mengambil bentuk yang sejajar dengan *reduced cost* pada MODI, yang memberi penjelasan atas keunggulannya secara empiris.

Dibandingkan keluarga SSM, AVG-LCM memerlukan waktu komputasi sekitar dua kali lipat, namun menghasilkan 10 solusi optimal lebih banyak dan optimality gap sekitar sepertiganya. Dalam konteks TP, tambahan waktu di tahap IBFS umumnya terbayar karena mengurangi atau meniadakan iterasi pada tahap perbaikan.

---

## 9. Referensi

- Z. A. M. S. Juman and M. A. Hoque, "An efficient heuristic to obtain a better initial feasible solution to the transportation problem," *Applied Soft Computing*, vol. 34, pp. 813–826, 2015.
- B. Amaliah, C. Fatichah, and E. Suryani, "Total opportunity cost matrix – Minimal total: A new approach to determine initial basic feasible solution of a transportation problem," *Egyptian Informatics Journal*, vol. 20, no. 2, pp. 131–141, 2019.
- B. Amaliah, C. Fatichah, and E. Suryani, "A new heuristic method of finding the initial basic feasible solution to solve the transportation problem," *Journal of King Saud University – Computer and Information Sciences*, 2020.
- B. Amaliah, C. Fatichah, and E. Suryani, "A supply selection method for better feasible solution of balanced transportation problem," *Expert Systems with Applications*, vol. 203, p. 117399, 2022.
- R. F. Bunyamin, B. Amaliah, and A. Saikhu, "Enhanced supply selection for better initial basic feasible solutions in transportation problems," *MethodsX*, vol. 16, p. 103825, 2026.
- R. F. Bunyamin, B. Amaliah, and A. Saikhu, "A cost supply method for finding an initial basic feasible solution of the transportation problem," *Engineering, Technology & Applied Science Research*, vol. 16, no. 2, pp. 33024–33030, 2026.
- B. Amaliah et al., "Supply average method for finding the initial basic feasible solution of transportation problem," *Emerging Science Journal*, vol. 10, no. 5, 2026.
