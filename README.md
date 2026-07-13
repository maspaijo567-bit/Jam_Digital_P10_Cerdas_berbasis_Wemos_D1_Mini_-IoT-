# 🕒 Jam Digital P10 Cerdas berbasis Wemos D1 Mini (IoT)

Proyek ini adalah sistem Jam Digital P10 pintar yang dikendalikan oleh mikrokontroler **Wemos D1 Mini (ESP8266)**. Sistem ini tidak hanya menampilkan waktu, tetapi juga dilengkapi dengan pemantauan suhu cuaca, sensor kecerahan otomatis (LDR), serta sistem saklar otomatis (Relay 2 Channel) yang jadwalnya dapat diatur sepenuhnya melalui antarmuka **Web Server (Tanpa Aplikasi Tambahan)**.

## ✨ Fitur Utama
* **Dual Time Sync:** Waktu selalu akurat berkat sinkronisasi otomatis ke internet (NTP) setiap 2 jam, didukung oleh baterai cadangan dari modul RTC DS1302 jika koneksi internet terputus.
* **Cuaca Terkini (Live Weather):** Menampilkan suhu cuaca sekitar menggunakan API gratis dari OpenWeatherMap.
* **Kecerahan Otomatis (Auto-Dimming):** Layar panel P10 akan menyesuaikan kecerahan secara otomatis berdasarkan intensitas cahaya ruangan menggunakan sensor LDR.
* **Kontrol Jadwal Relay via Web Server:** Memiliki halaman web (*Captive Portal/AP Mode*) untuk mengatur Jam dan Menit (ON/OFF) untuk 2 buah lampu/beban listrik terpisah.
* **Memori Permanen (EEPROM):** Pengaturan nama WiFi (SSID), Password, dan Jadwal Relay tidak akan hilang meskipun alat dimatikan atau listrik padam.
* **Dual WiFi Mode (AP + STA):** Bertindak sebagai pemancar WiFi mandiri (`Jam_P10_Config`) untuk keperluan pengaturan *setup*, sekaligus sebagai penerima sinyal WiFi rumah untuk sinkronisasi data internet.

## 🛠️ Perangkat Keras yang Dibutuhkan
1. Wemos D1 Mini (ESP8266)
2. Panel LED P10 (Single Color)
3. Modul RTC DS1302 + Baterai CR2032
4. Sensor Cahaya LDR + Resistor 10k Ohm
5. Modul Relay 2 Channel **(Tipe Optocoupler Isolated)**
6. Kabel Jumper secukupnya & Catu Daya (Adaptor 5V 5A - 10A)

## 📌 Pemetaan Jalur Kabel (*Pinout Mapping*) Teruji!
Konfigurasi pin ini dirancang khusus untuk menghindari *Hardware Boot-State Conflict* pada ESP8266 (terutama pada jalur TX/RX).

| Komponen | Pin Komponen | Pin Wemos D1 Mini | Catatan Khusus |
| :--- | :--- | :--- | :--- |
| **Panel P10** | `CLK`, `R`, `SCK`, `OE`, `A`, `B` | `D5`, `D7`, `D3`, `D8`, `D0`, `D6` | Standard library DMDESP |
| **Modul Relay** | `IN1` (Relay 1) | **TX** | Jalur khusus setelah `Serial.end()` |
| **Modul Relay** | `IN2` (Relay 2) | **D1** | Sangat stabil & bersih dari interupsi arus |
| **RTC DS1302** | `DAT`, `CLK`, `RST/CE` | `D4`, `D2`, **RX** | RX menoleransi sinyal HIGH dari chip USB |
| **Sensor LDR** | Pembacaan Data Analog | **A0** | Gunakan sirkuit pembagi tegangan (10k ke GND) |

> **PERINGATAN HARDWARE RELAY:** Wajib menggunakan Relay *Optocoupler*. **Cabut Jumper Plastik JD-VCC**. Sambungkan pin `VCC` (deretan IN1/IN2) ke **3.3V** Wemos, dan pin `JD-VCC` yang jumpernya dilepas ke **5V** Wemos. Ini mencegah arus bocor dari mikrokontroler.

## 🚀 Cara Instalasi (*Flashing*)
1. Pastikan Anda menggunakan Arduino IDE dengan dukungan *board* ESP8266 terinstal.
2. Unduh/Instal library berikut melalui Library Manager:
   - `ArduinoJson` (v6.x)
   - `NTPClient`
   - `Rtc_Pcf8563` / `Rtc by Makuna` (untuk RtcDS1302)
   - `DMDESP` (untuk P10 ESP8266)
3. **Penting:** Cabut kabel dari pin **RX** di Wemos saat Anda menekan tombol *Upload* di Arduino IDE agar tidak terjadi *error timeout*. Tancapkan kembali setelah proses *Done Uploading*.
4. Ganti variabel `apiKey` dan `city` pada kode program dengan data API OpenWeatherMap milik Anda.

## 📱 Cara Penggunaan Web Server (Konfigurasi Alat)
1. Setelah kode berhasil diunggah, nyalakan alat.
2. Buka pengaturan WiFi pada *Smartphone* atau Laptop Anda.
3. Cari dan hubungkan ke jaringan WiFi bernama **`Jam_P10_Config`** (Password: `12345678`).
4. Buka aplikasi *Browser* (Chrome/Safari), lalu ketikkan alamat IP: **`192.168.4.1`**.
5. Halaman **Pusat Pengaturan Jam P10** akan terbuka.
6. Masukkan nama WiFi rumah Anda, Password WiFi, dan atur Jadwal Jam & Menit untuk Relay 1 maupun Relay 2.
7. Klik **"Simpan & Hubungkan Alat"**. Wemos akan melakukan *restart* otomatis dan tersambung ke jaringan rumah Anda sambil menjalankan jadwal yang baru!

## 📜 Lisensi
Silakan memodifikasi, mendistribusikan, dan menggunakan kode proyek ini untuk keperluan pribadi maupun pembelajaran *Internet of Things*.