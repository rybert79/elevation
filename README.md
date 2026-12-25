# Alat Ukur Tinggi Bangunan

Aplikasi C++ berbasis terminal (Termux) yang mengukur tinggi bangunan menggunakan sensor gravitasi Android dan trigonometri.

## Cara Kerja

Aplikasi ini menggunakan **dua tahap pengukuran**:

1. **Baseline** — HP dipegang datar (sejajar mata), membaca vektor gravitasi sebagai referensi horizontal.
2. **Target** — HP diarahkan ke puncak bangunan, membaca vektor gravitasi pada sudut elevasi.

Sudut elevasi dihitung dari **dot product** dua vektor (bebas gimbal lock), lalu tinggi bangunan dihitung:

```
tinggi = jarak × tan(θ) + tinggi_mata
```

## Persyaratan

| Komponen |     Keterangan       |
|----------|----------------------|
| OS       |  Android             |
| Terminal |  Termux              |
| Paket    | `termux-api` (wajib) |
| Sensor   |  AK09918             |
| Compiler | `g++`        (C++17) |

### Instalasi dependensi

```bash
pkg update && pkg upgrade
pkg install termux-api
pkg install clang
```

Pastikan aplikasi **Termux:API** juga terpasang dan sensor gravity tersedia:

```bash
termux-sensor-list | grep -i gravity
```

## Kompilasi

```bash
g++ -std=c++17 -O2 -o ukur_tinggi elevasi.cpp -lm
```

## Cara Pakai

```bash
./ukur_tinggi
```

Alur:

1. Aplikasi menampilkan hitung mundur 3 detik → **pegang HP datar** (landscape, tombol volume di atas).
2. Getar → aplikasi merekam baseline (2 detik).
3. Hitung mundur 3 detik → **arahkan HP ke puncak bangunan**.
4. Getar → aplikasi merekam sudut (5 detik).
5. Masukkan jarak ke bangunan (meter).
6. Hasil tinggi bangunan ditampilkan.

## Konstanta

|   Konstanta   |       Nilai       |               Keterangan                     |
|---------------|-------------------|----------------------------------------------|
| `TINGGI_MATA` |      1.63 m       | Tinggi mata pengguna (ubah sesuai kebutuhan) |
| `NAMA_SENSOR` | `AK09918-gravity` | Nama sensor gravity                          |



## Catatan

- **Posisi HP**: landscape, sisi tombol volume menghadap atas.
- Semakin jauh jarak ke bangunan, semakin akurat hasil (error sudut kecil → error tinggi kecil).