# ESP32-CAM IoT Honeypot & MQTT Log Collector

Simulasi *low-interaction honeypot* menggunakan mikrokontroler **ESP32-CAM** yang meniru tampilan login web admin IP Camera (`HTTP/80`). Setiap akses ke halaman login, percobaan *brute-force*, maupun *scanning* direktori dikirimkan secara *real-time* lewat protokol **MQTT** ke server **Ubuntu** untuk disimpan sebagai log serangan.

## Gambaran Sistem
Karena memori flash di ESP32-CAM terbatas untuk menyimpan log dalam jumlah banyak, pencatatan log dipisah ke server terpusat dalam satu jaringan lokal:
- **Node Honeypot:** AI-Thinker ESP32-CAM (Wi-Fi 2.4 GHz, IP `192.168.1.9`) menjalankan web server palsu di port `80`.
- **Broker & Collector:** VM Ubuntu Server di VMware (mode jaringan *Bridged*, IP `192.168.1.8`) menjalankan **Eclipse Mosquitto** pada port `1883` dengan topik `honeypot/esp32cam/alerts`.

## Endpoint Jebakan
- `GET /` — Menampilkan halaman form login palsu (`IPCam Admin Login`).
- `POST /login` — Menangkap input `username` dan `password` yang dikirim penyerang lalu membalas dengan `401 Unauthorized`.
- `GET /status` — Mengembalikan respons JSON status kamera palsu untuk memancing *scanner* perangkat IoT.
- `404 Handler` — Mencatat setiap percobaan akses ke *path* sensitif seperti `/admin/config.bak`.

## Cara Menjalankan

### 1. Setup Broker & Collector di Ubuntu Server
Install Mosquitto dan buka akses listener pada jaringan lokal:
```bash
sudo apt update && sudo apt install -y mosquitto mosquitto-clients python3-paho-mqtt
echo -e "listener 1883 0.0.0.0\nallow_anonymous true" | sudo tee /etc/mosquitto/conf.d/listener.conf
sudo systemctl restart mosquitto