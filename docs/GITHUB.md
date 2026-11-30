# Cara Membuat Repository GitHub untuk ThermoGuard-CPS

## Cara termudah — melalui browser

1. Buat/login akun di https://github.com/.
2. Masuk ke https://github.com/new.
3. Isikan nama misalnya `ThermoGuard-CPS-Kelompok-2` dan deskripsi `Sistem monitoring dan proteksi ruang server berbasis ESP32, MQTT, dan dashboard web`.
4. Pilih **Private** jika masih ada bagian sensitif/yang belum boleh dibagikan, atau **Public** sesudah pemeriksaan keamanan dan kesepakatan kelompok.
5. **Jangan pilih inisialisasi README, .gitignore, atau license otomatis** karena starter ini sudah berisi README dan .gitignore; lisensi perlu diputuskan oleh tim.
6. Klik **Create repository**.
7. Ekstrak file ZIP starter pada komputer. Masuk ke repository kosong di browser lalu pilih **uploading an existing file** atau **Add file → Upload files**.
8. Masukkan **isi folder `ThermoGuard-CPS-GitHub/`**, bukan file ZIP. Pastikan folder `firmware/`, `docs/`, `frontend/`, `config/`, `examples/`, `assets/` tetap terbentuk. Periksa bahwa `.gitignore` juga terunggah.
9. Isi pesan commit `Initial commit: dokumentasi dan firmware ThermoGuard CPS`, lalu klik **Commit changes**.
10. Dari halaman repo klik **Settings → Collaborators** (atau **Collaborators and teams** sesuai tipe repo), undang rekan kelompok.

### Alternatif — melalui Git di Windows (PowerShell)

Jalankan setelah membuat **repository kosong** di GitHub dan mengekstrak ZIP di folder Downloads:

```powershell
cd "$env:USERPROFILE\Downloads\ThermoGuard-CPS-GitHub"
git init
git add .
git commit -m "Initial commit: ThermoGuard CPS"
git branch -M main
git remote add origin https://github.com/USERNAME/ThermoGuard-CPS-Kelompok-2.git
git push -u origin main
```

Ganti `USERNAME` dan `ThermoGuard-CPS-Kelompok-2` dengan alamat repository GitHub yang benar. Jika Git menanyakan identitas, atur `git config --global user.name` dan `git config --global user.email`. Autentikasi ke GitHub melalui cara yang didukung Git Credential Manager/GitHub Desktop; **jangan menyimpan password/token pada source**.

## Menambahkan source website kemudian

Salin **kode proyek website asli** yang dipakai untuk Vercel ke folder `frontend/`, kemudian perbarui README dan dokumentasi build. Jangan memasukkan `.env`, API key, token bot, atau password. Commit perubahan dan push ulang.

## Checklist sebelum dinilai

- README menjelaskan tujuan, perangkat, arsitektur, cara kerja, cara menjalankan, dan kontribusi anggota.
- Firmware tersedia dan `secrets.h` tidak pernah ikut di-commit.
- Source dashboard tersedia di repo atau secara jujur dinyatakan belum disertakan.
- Diagram wiring sesuai perangkat fisik.
- Ada bukti uji NORMAL, WARNING, CRITICAL, serta uji MQTT offline/reconnect.
- Ada tautan demo https://thermoguard-cps-kel2.vercel.app/.
- Seluruh anggota sudah bisa mengakses atau berkontribusi ke repository.
