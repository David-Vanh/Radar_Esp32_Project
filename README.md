# RADAR ESP32 Project | Dự án RADAR sử dụng ESP32

**A two-board radar-style scanning and display project using ESP32, HC-SR04, SG90 and a GC9A01 round TFT display.**  
**Dự án quét và hiển thị RADAR sử dụng hai bo mạch ESP32, cảm biến HC-SR04, servo SG90 và màn hình TFT tròn GC9A01.**

> **Project status / Trạng thái:** Working dual-ESP32 firmware with UART telemetry and circular TFT radar display. / Mã nguồn hoàn chỉnh cho hệ thống hai bo mạch ESP32 giao tiếp UART và hiển thị radar trên màn hình tròn TFT.

---

## English

### 1. Overview

This project is divided between two microcontroller boards:

- **ESP32 Dev Module (`duanradaesp32dev.ino`):** measures distance using an HC-SR04 ultrasonic sensor, sweeps an SG90 servo, drives a multi-stage proximity buzzer, and transmits angle/distance frames over UART.
- **ESP32-C3 (`duanradaesp32c3.ino`):** receives serial telemetry and renders a phosphor-style radar sweep, target blip, angle, and distance readout on a GC9A01 round TFT display.

**Key Operational Specifications:**

- **Scan Range & Timing:** `0°` to `180°` sweep at a `20 ms` step interval (`25,000 µs` ultrasonic echo timeout).
- **Display Range & UI:** `0 – 100 cm` detection radius mapped onto 5 concentric rings (`20 px` step) on a `240×240` GC9A01 display, featuring a `20°` 4-stage fading green sweep trail and red target markers. Out-of-range readings (`> 100 cm` or no echo) display as `--.- cm`.
- **Buzzer Proximity Alert Zones:**
  - `≤ 10 cm`: Fast alert (`100 ms` toggle interval)
  - `10 cm – 50 cm`: Medium alert (`250 ms` toggle interval)
  - `50 cm – 100 cm`: Slow alert (`600 ms` toggle interval)
  - `> 100 cm` or out of range: Silent

### 2. System architecture

```text
HC-SR04 ──> ESP32 Dev ── UART serial data ──> ESP32-C3 ──> GC9A01 TFT
                 │                                  │
              SG90 servo                         Radar display
              Buzzer
```

The sender formats each data frame as:

```text
<angle,distance>
```

Example:

```text
<45,32.5>
```

The serial speed configured in both sketches is **115200 baud**.

### 3. Repository structure

```text
Radar_Esp32_Project/
├── README.md
├── duanradaesp32dev.ino
└── duanradaesp32c3.ino
```

### 4. Hardware

| Board / component | Role |
|---|---|
| ESP32 Dev Module | Sensor reading, servo and buzzer control, serial sender |
| ESP32-C3 | Serial receiver and circular TFT display controller |
| HC-SR04 | Ultrasonic distance measurement (`5 V`) |
| SG90 | Micro servo (`180°`) rotating the ultrasonic sensor |
| Buzzer | Active buzzer for audible proximity indication |
| GC9A01 round TFT | `1.28"` (`240×240`, SPI, `3.3 V`) radar graphical display |
| External 5 V supply & resistors | Dedicated `5 V` rail for SG90 servo and voltage divider (`5 V → 3.3 V`) for `ECHO` |

### 5. Pin information from the source code

#### ESP32 Dev Module (`duanradaesp32dev.ino`)

| Signal | GPIO / connection |
|---|---|
| HC-SR04 TRIG | GPIO12 |
| HC-SR04 ECHO | GPIO14 (through a voltage divider when the sensor is powered at 5 V) |
| Buzzer + | GPIO5 |
| Buzzer - | GND |
| SG90 signal | GPIO4 |
| HC-SR04 VCC | 5 V |
| HC-SR04 GND | GND |
| SG90 red wire | External 5 V supply |
| SG90 brown wire | GND |

The servo supply ground and ESP32 ground must be connected together.

#### ESP32-C3 + GC9A01 (`duanradaesp32c3.ino`)

| GC9A01 signal | ESP32-C3 GPIO |
|---|---|
| SCL | GPIO4 |
| SDA | GPIO6 |
| DC | GPIO9 |
| CS | GPIO10 |
| RST | GPIO8 |
| VCC | 3.3 V |
| GND | GND |

### 6. UART connection — important configuration note

Both sketches currently call:

```cpp
Serial.begin(115200);
```

Because `Serial` uses the default board UART mapping rather than custom `HardwareSerial` pins:

- **Default Hardware UART Wiring (One-Way Telemetry):**
  - Connect **ESP32 Dev `TX0` (`GPIO1`)** $\rightarrow$ **ESP32-C3 `RX` (`GPIO20`)**.
  - Connect **ESP32 Dev `GND`** $\leftrightarrow$ **ESP32-C3 `GND`**.
- **Important Notes:**
  - If your ESP32-C3 board has *USB CDC On Boot* enabled in Arduino IDE, `Serial` may route to the native USB port instead of `GPIO20/21`. Either disable *USB CDC On Boot* for hardware UART communication or switch the receiver to `Serial1` on dedicated RX/TX pins.
  - Use `3.3 V`-compatible UART logic, do not connect two TX pins together, and do not assume the USB ports link UART between the two boards.

### 7. Software and libraries

Developed for the Arduino IDE.

Libraries referenced by the sketches:

- `ESP32Servo`
- `Adafruit GFX Library`
- `Adafruit GC9A01A`

The sketches also use standard Arduino / C library facilities such as `SPI`, `stdlib.h`, and `string.h`.

Install the required libraries through Arduino IDE Library Manager and select the correct board and port before uploading each sketch.

### 8. How to upload

1. Open `duanradaesp32dev.ino` in Arduino IDE.
2. Select the correct **ESP32 Dev Module** board and COM port, then upload.
3. Open `duanradaesp32c3.ino` in Arduino IDE.
4. Select the correct **ESP32C3 Dev Module** board and COM port, then upload.
5. Connect the UART link (`TX0` $\rightarrow$ `RX`) and common `GND`, apply power to both boards and the external `5 V` servo supply, and verify the sweep on the GC9A01 display.

### 9. Current implementation notes

- The ESP32 Dev sketch updates the servo scan angle, reads the ultrasonic sensor, drives the buzzer, and sends `<angle,distance>` frames.
- The ESP32-C3 sketch parses `<angle,distance>` frames and renders the circular radar display.
- The sender uses a `20 ms` scan interval setting, but the ultrasonic measurement timeout is `25,000` microseconds (`25 ms`). Actual scan timing can therefore be slightly longer than `20 ms` when no echo is detected.
- The receiver currently parses values without explicit range validation for angle and distance.
- The sweep-tail erase routine uses the current direction; storing the previous sweep direction separately can improve trail cleanup right when the servo reverses at `0°` and `180°`.

### 10. Future improvements

- Explicitly configure `HardwareSerial` (`Serial1`) pins for inter-board UART so the USB serial monitor remains free for debugging.
- Add a wiring diagram and real hardware photos to the repository.
- Add input range validation and signal-loss timeout handling on the receiver.
- Improve sweep-tail cleanup at direction reversal boundaries.
- Document tested board package versions and library versions.

---

## Tiếng Việt

### 1. Giới thiệu

Dự án được chia thành hai bo mạch vi điều khiển:

- **ESP32 Dev Module (`duanradaesp32dev.ino`):** đọc khoảng cách bằng cảm biến siêu âm HC-SR04, điều khiển góc quay servo SG90, điều khiển còi buzzer cảnh báo đa cấp và gửi khung dữ liệu góc/khoảng cách qua UART.
- **ESP32-C3 (`duanradaesp32c3.ino`):** nhận dữ liệu Serial và vẽ giao diện RADAR gồm tia quét phosphor, điểm mục tiêu, góc quay và khoảng cách trên màn hình TFT tròn GC9A01.

**Thông số kỹ thuật hoạt động chính:**

- **Góc quét & Chu kỳ:** Quét từ `0°` đến `180°` với chu kỳ mỗi bước `20 ms` (thời gian chờ xung phản hồi siêu âm tối đa `25.000 µs`).
- **Phạm vi hiển thị & Giao diện:** Bán kính hiển thị `0 – 100 cm` ánh xạ lên 5 vòng tròn đồng tâm (mỗi vòng cách nhau `20 px`) trên màn hình tròn GC9A01 `240×240 px`, kết hợp vệt đuôi quét màu xanh lá mờ dần 4 cấp độ (dài `20°`) và chấm đỏ báo mục tiêu. Khi ngoài tầm đo (`> 100 cm` hoặc không có phản hồi), màn hình hiển thị `--.- cm`.
- **Các ngưỡng cảnh báo âm thanh của Buzzer:**
  - `≤ 10 cm`: Kêu dồn dập (chu kỳ đảo trạng thái `100 ms`)
  - `10 cm – 50 cm`: Kêu nhanh vừa (chu kỳ `250 ms`)
  - `50 cm – 100 cm`: Kêu chậm (chu kỳ `600 ms`)
  - `> 100 cm` hoặc ngoài tầm đo: Tắt còi

### 2. Kiến trúc hệ thống

```text
HC-SR04 ──> ESP32 Dev ── dữ liệu UART ──> ESP32-C3 ──> Màn hình GC9A01
                 │                              │
              Servo SG90                    Hiển thị RADAR
              Buzzer
```

ESP32 Dev gửi dữ liệu theo định dạng:

```text
<angle,distance>
```

Ví dụ:

```text
<45,32.5>
```

Tốc độ Serial được thiết lập trong cả hai chương trình là **115200 baud**.

### 3. Cấu trúc Repository

```text
Radar_Esp32_Project/
├── README.md
├── duanradaesp32dev.ino
└── duanradaesp32c3.ino
```

### 4. Phần cứng

| Bo mạch / linh kiện | Chức năng |
|---|---|
| ESP32 Dev Module | Đọc cảm biến, điều khiển servo và buzzer, gửi dữ liệu |
| ESP32-C3 | Nhận dữ liệu Serial và điều khiển màn hình TFT tròn |
| HC-SR04 | Đo khoảng cách bằng sóng siêu âm (`5 V`) |
| SG90 | Động cơ servo (`180°`) quay cảm biến siêu âm |
| Buzzer | Còi chủ động cảnh báo khoảng cách bằng âm thanh |
| TFT tròn GC9A01 | Màn hình hiển thị giao diện RADAR (`1.28"`, `240×240`, SPI, `3.3 V`) |
| Nguồn 5 V ngoài & điện trở | Cấp nguồn `5 V` riêng cho servo SG90 và làm mạch chia áp (`5 V → 3.3 V`) cho chân `ECHO` |

### 5. Thông tin chân kết nối theo mã nguồn

#### ESP32 Dev Module (`duanradaesp32dev.ino`)

| Tín hiệu | GPIO / kết nối |
|---|---|
| HC-SR04 TRIG | GPIO12 |
| HC-SR04 ECHO | GPIO14 (qua mạch chia áp nếu cảm biến dùng nguồn 5 V) |
| Buzzer + | GPIO5 |
| Buzzer - | GND |
| Tín hiệu SG90 | GPIO4 |
| HC-SR04 VCC | 5 V |
| HC-SR04 GND | GND |
| Dây đỏ SG90 | Nguồn 5 V bên ngoài |
| Dây nâu SG90 | GND |

GND của nguồn servo phải nối chung với GND của ESP32.

#### ESP32-C3 và GC9A01 (`duanradaesp32c3.ino`)

| Tín hiệu GC9A01 | GPIO ESP32-C3 |
|---|---|
| SCL | GPIO4 |
| SDA | GPIO6 |
| DC | GPIO9 |
| CS | GPIO10 |
| RST | GPIO8 |
| VCC | 3.3 V |
| GND | GND |

### 6. Kết nối UART — lưu ý cấu hình quan trọng

Cả hai chương trình hiện tại đều sử dụng:

```cpp
Serial.begin(115200);
```

Do `Serial` dùng cấu hình UART mặc định của bo mạch thay vì khai báo chân riêng qua `HardwareSerial`:

- **Sơ đồ đấu nối UART phần cứng mặc định (truyền một chiều):**
  - Nối **ESP32 Dev `TX0` (`GPIO1`)** $\rightarrow$ **ESP32-C3 `RX` (`GPIO20`)**.
  - Nối chung **ESP32 Dev `GND`** $\leftrightarrow$ **ESP32-C3 `GND`**.
- **Lưu ý kỹ thuật:**
  - Nếu bo mạch ESP32-C3 đang bật tùy chọn *USB CDC On Boot* trong Arduino IDE, cổng `Serial` sẽ ưu tiên xuất ra cổng USB thay vì chân phần cứng `GPIO20/21`. Khi đó cần tắt *USB CDC On Boot* hoặc chuyển code nhận sang `Serial1` trên cặp chân RX/TX riêng.
  - Sử dụng mức logic UART `3.3 V`, không nối hai chân TX với nhau và không mặc định rằng hai cổng USB chính là đường truyền UART giữa hai bo mạch.

### 7. Phần mềm và thư viện

Dự án được lập trình bằng Arduino IDE.

Các thư viện được sử dụng trong hai file code:

- `ESP32Servo`
- `Adafruit GFX Library`
- `Adafruit GC9A01A`

Ngoài ra, chương trình sử dụng các thư viện tiêu chuẩn của Arduino/C như `SPI`, `stdlib.h` và `string.h`.

Cài đặt các thư viện cần thiết thông qua Library Manager của Arduino IDE. Chọn đúng loại bo mạch và cổng COM trước khi nạp chương trình.

### 8. Hướng dẫn nạp chương trình

1. Mở `duanradaesp32dev.ino` bằng Arduino IDE.
2. Chọn đúng bo mạch **ESP32 Dev Module** và cổng COM, sau đó nạp chương trình.
3. Mở `duanradaesp32c3.ino` bằng Arduino IDE.
4. Chọn đúng bo mạch **ESP32C3 Dev Module** và cổng COM, sau đó nạp chương trình.
5. Đấu nối dây UART (`TX0` $\rightarrow$ `RX`), nối chung `GND`, cấp nguồn cho hai bo mạch cùng nguồn `5 V` ngoài cho servo và kiểm tra tia quét trên màn hình GC9A01.

### 9. Ghi chú về phiên bản hiện tại

- ESP32 Dev cập nhật góc quét servo, đo khoảng cách, điều khiển còi buzzer và gửi gói dữ liệu `<angle,distance>`.
- ESP32-C3 phân tích gói dữ liệu `<angle,distance>` và vẽ giao diện RADAR.
- Chương trình gửi đặt chu kỳ quét là `20 ms`, nhưng timeout đo siêu âm là `25.000` micro giây (`25 ms`). Vì vậy chu kỳ thực tế có thể dài hơn `20 ms` khi không có vật cản phản xạ.
- Chương trình nhận chưa kiểm tra đầy đủ giới hạn hợp lệ của góc và khoảng cách.
- Hàm xóa đuôi tia quét đang sử dụng hướng quét hiện tại. Có thể cải thiện bằng cách lưu hướng quét trước đó để xử lý sạch vệt quét hơn khi servo đảo chiều tại hai biên `0°` và `180°`.

### 10. Hướng phát triển

- Khai báo rõ cặp chân UART riêng bằng `HardwareSerial` (`Serial1`) cho cả hai bo mạch để giữ cổng USB phục vụ việc gỡ lỗi (Debug).
- Bổ sung sơ đồ đấu dây và ảnh chụp thực tế của dự án.
- Bổ sung kiểm tra miền giá trị dữ liệu nhận và xử lý trạng thái mất kết nối UART.
- Cải thiện thuật toán xóa đuôi tia quét tại thời điểm đảo chiều.
- Ghi lại phiên bản gói bo mạch ESP32 và phiên bản các thư viện đã kiểm thử.

---

## License / Giấy phép

This project is open-source and available for educational and personal use under the MIT License.  
Dự án mã nguồn mở phục vụ mục đích học tập và nghiên cứu theo giấy phép MIT.
