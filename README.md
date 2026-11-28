# Two-Road Traffic Light System on X-NUCLEO-F103RB (CO3009)

Hệ thống điều khiển đèn giao thông 2 tuyến đường tích hợp đo môi trường (DHT20) và màn hình hiển thị I2C LCD 1602 trên vi điều khiển **STM32F103RB** (kit **NUCLEO-F103RB**), vận hành hoàn toàn trên nền tảng **O(1) Cooperative Task Scheduler** không sử dụng `HAL_Delay()`.

---

## 1. Cấu trúc thư mục dự án (Folder Structure)

```text
Report_Microprocessors_Microcontrollers/
├── Core/
│   ├── Inc/                        # Header files (.h) - Giao diện API các tầng
│   │   ├── main.h                  # Định nghĩa chân GPIO (Pin/Port labels từ .ioc)
│   │   ├── global.h                # Biến trạng thái hệ thống, thời gian đèn & kênh Timer
│   │   ├── scheduler.h             # Lõi bộ lập lịch O(1) (sTask, Relative Delay, One-shot)
│   │   ├── software_timer.h        # Bộ định thời mềm đa kênh (chu kỳ tick 10ms)
│   │   ├── button.h                # Driver chống rung 3 tầng & phát hiện nhấn giữ
│   │   ├── traffic_light.h         # Driver điều khiển module đèn giao thông 2-bit
│   │   ├── i2c_scan.h              # Quét địa chỉ thiết bị I2C 7-bit & khôi phục bus
│   │   ├── dht20.h                 # Driver cảm biến nhiệt độ & độ ẩm DHT20 (Non-blocking)
│   │   ├── lcd.h                   # Driver màn hình LCD 1602 I2C (PCF8574 / Grove)
│   │   ├── fsm_tuning.h            # Máy trạng thái cài đặt thời gian & kiểm tra ràng buộc
│   │   ├── stm32f1xx_hal_conf.h    # Cấu hình thư viện STM32F1 HAL
│   │   └── stm32f1xx_it.h          # Khai báo trình phục vụ ngắt (ISR)
│   ├── Src/                        # Source files (.c) - Hiện thực chi tiết từng module
│   │   ├── main.c                  # Khởi tạo ngoại vi, đăng ký task và vòng lặp Dispatch
│   │   ├── global.c                # Dữ liệu toàn cục & cập nhật giao diện LCD 2 dòng
│   │   ├── scheduler.c             # Giải thuật O(1) Update, Add/Delete/Dispatch & One-shot
│   │   ├── software_timer.c        # Đếm lùi thời gian mềm dựa trên tick 10ms
│   │   ├── button.c                # Lọc dội phím 3 mẫu liên tiếp (30ms) & lặp 200ms khi giữ
│   │   ├── traffic_light.c         # Giải mã 4 trạng thái đèn (RED, GREEN, AMBER, OFF)
│   │   ├── i2c_scan.c              # Quét bus I2C1 (0x01..0x7F) xuất log qua UART2
│   │   ├── dht20.c                 # Giao tiếp DHT20 CRC-8 + One-shot task đọc sau 90ms
│   │   ├── lcd.c                   # Điều khiển LCD 1602 không nhấp nháy, in số thực độc lập
│   │   ├── fsm_tuning.c            # Menu chỉnh Red/Green/Amber & validate R = G + Y
│   │   ├── stm32f1xx_hal_msp.c     # Khởi tạo mức thấp GPIO/I2C1 (xử lý Errata BUSY)/TIM2/UART2
│   │   └── stm32f1xx_it.c          # Ngắt định thời TIM2 (10ms) gọi SCH_Update()
│   └── Startup/
│       └── startup_stm32f103rbtx.s # Vector ngắt khởi động chip STM32F103RBTx
├── Drivers/                        # Thư viện chuẩn CMSIS & STM32F1xx_HAL_Driver của ST
├── Repor_MCU.ioc                   # File cấu hình phần cứng STM32CubeMX
├── STM32F103RBTX_FLASH.ld          # Linker script bố trí bộ nhớ Flash / SRAM
└── README.md                       # Tài liệu hướng dẫn biên dịch, nạp và vận hành
```

---

## 2. Kết nối phần cứng (Hardware Pin Mapping)

| Ngoại vi / Module | Ký hiệu Shield / Kit | Chân STM32 | Cấu hình GPIO / Ngoại vi | User Label (`.ioc`) |
| :--- | :--- | :--- | :--- | :--- |
| **Đèn giao thông Tuyến 1** | `D3`, `D4` | `PB3`, `PB5` | `GPIO_Output` Push-Pull | `TL1_A`, `TL1_B` |
| **Đèn giao thông Tuyến 2** | `D5`, `D6` | `PB4`, `PB10` | `GPIO_Output` Push-Pull | `TL2_A`, `TL2_B` |
| **Nút nhấn 1 (Board 1 - Trái)** | `D7` | `PA8` | `GPIO_Input` Pull-Up | `BTN_1` (Mode / Chọn pha) |
| **Nút nhấn 2 (Board 1 - Phải)** | `D8` | `PA9` | `GPIO_Input` Pull-Up | `BTN_2` (Lưu / Về Auto) |
| **Nút nhấn 3 (Board 2 - Trái)** | `D9` | `PC7` | `GPIO_Input` Pull-Up | `BTN_3` (Giảm `-1s` / Tuyến 1 Xanh) |
| **Nút nhấn 4 (Board 2 - Phải)** | `D10` | `PB6` | `GPIO_Input` Pull-Up | `BTN_4` (Tăng `+1s` / Tuyến 2 Xanh) |
| **Nút nhấn USER trên Nucleo** | `B1` (Nút xanh) | `PC13` | `GPIO_Input` (Active LOW) | `B1` |
| **LED Heartbeat trên Nucleo** | `LD2` | `PA5` | `GPIO_Output` Push-Pull | `LD2` |
| **Cảm biến DHT20 & LCD 1602** | Cổng **I2C** (`D15`/`D14`) | `PB8` (SCL), `PB9` (SDA) | `I2C1` Remap (`AF_OD`, 100 kHz) | `I2C1_SCL`, `I2C1_SDA` |
| **Cổng Debug Log (ST-Link VCP)** | USB Mini-B ST-Link | `PA2` (TX), `PA3` (RX) | `USART2` Asynchronous (`115200 8N1`) | `USART_TX`, `USART_RX` |

> **Lưu ý phần cứng:**
> - Cảm biến **DHT20** (địa chỉ 7-bit `0x38`) và **LCD I2C** (`0x21` mặc định kit OhStem Bách Khoa, hoặc `0x27`, `0x3F`, `0x3E`) mắc song song trên cùng bus **I2C1 (`PB8`/`PB9`)**.
> - Nếu màn hình LCD sáng đèn nền nhưng chưa thấy chữ, dùng tua-vít xoay nhẹ biến trở màu xanh ở mặt sau module PCF8574 để chỉnh độ tương phản.

---

## 3. Hướng dẫn Biên dịch & Nạp chương trình (Build & Flash)

1. **Mở dự án trong STM32CubeIDE:**
   - Chọn **File -> Open Projects from File System...** (hoặc **Import -> Existing Projects into Workspace**).
   - Nhấn **Directory...** và trỏ tới thư mục chứa file `.project` và `Repor_MCU.ioc` (`Report_Microprocessors_Microcontrollers`).
   - Tích chọn project `Repor_MCU` và nhấn **Finish**.

2. **Biên dịch mã nguồn (Build):**
   - Nhấn tổ hợp phím **`Ctrl + B`** (hoặc chuột phải vào tên project -> **Build Project**).
   - Kiểm tra cửa sổ **Console** xác nhận tạo file `Repor_MCU.elf` thành công với `0 errors`.

3. **Nạp chương trình xuống kit X-NUCLEO-F103RB (Flash & Run):**
   - Cắm cáp USB kết nối mạch **NUCLEO-F103RB** với máy tính (đảm bảo cấu hình `SYS -> Debug = Serial Wire` được giữ nguyên).
   - Nhấn biểu tượng **Run** (nút Play màu xanh lá trên thanh công cụ) hoặc chọn **Run -> Run As -> STM32 Cortex-M C/C++ Application**.
   - *(Tùy chọn)* Mở phần mềm Serial Terminal (PuTTY / TeraTerm / STM32CubeIDE Serial Monitor) ở tốc độ **`115200` baud, `8-N-1`** để xem bảng kết quả quét địa chỉ I2C lúc khởi động và log nhiệt độ/độ ẩm DHT20 mỗi `2.5 giây`.

---

## 4. Hướng dẫn Vận hành Hệ thống (Operation Guide)

### 4.1. Bảng chức năng nút nhấn (2 Board Nút Đôi)

| Cụm Nút & Chân | Chế độ Tự động (`AUTO`) | Chế độ Thủ công (`MANUAL`) | Chế độ Cài đặt (`TUNING`) |
| :--- | :--- | :--- | :--- |
| **`BTN_1` (`D7` – Board 1 Trái)** | Chuyển sang **`MANUAL`** | Chuyển sang **`TUNING`** | • **Nhấn ngắn**: Đổi pha chỉnh (`RED` -> `GRN` -> `AMB`)<br>• **Nhấn giữ (>= 1s)**: Hủy, giữ số cũ & về `AUTO` |
| **`BTN_2` (`D8` – Board 1 Phải)** | *(Đang ở Auto)* | **Thoát về `AUTO`** | **Xác nhận Lưu (`Save`)** & quay về `AUTO` |
| **`BTN_3` (`D9` – Board 2 Trái)** | — | Bật **Tuyến 1 XANH** *(qua đệm Vàng 2s)* | **Giảm `-1s`** *(nhấn giữ giảm nhanh `200ms`)* |
| **`BTN_4` (`D10` – Board 2 Phải)** | — | Bật **Tuyến 2 XANH** *(qua đệm Vàng 2s)* | **Tăng `+1s`** *(nhấn giữ tăng nhanh `200ms`)* |
| **`BTN_USER` (`PC13` Nucleo)** | Chuyển sang `MANUAL` | Chuyển sang `TUNING` | Hủy chỉnh sửa (Cancel), về `AUTO` |

### 4.2. Hiển thị trên màn hình LCD 16x2

- **Khi hoạt động ở chế độ Tự động (`MODE_AUTO`):**
  - **Dòng 1**: Trạng thái chế độ, màu đèn hiện tại (`R`/`G`/`Y`) và bộ đếm lùi từng tuyến đường, ví dụ:
    ```text
    AUTO G1:03 R2:05
    ```
  - **Dòng 2**: Nhiệt độ (`°C`) và độ ẩm tương đối (`%`) từ cảm biến DHT20 cập nhật định kỳ mỗi `2.5s`:
    ```text
    T:28.5C  H:65%  
    ```

- **Khi hoạt động ở chế độ Cài đặt thời gian (`MODE_TUNING`):**
  - Đang chọn chỉnh màu nào thì **đèn LED màu đó nhấp nháy tốc độ `2 Hz` (`250ms`)** trên cả 2 trụ (riêng khi chỉnh **Xanh `[GRN]`**, đèn Xanh 2 trụ chớp **so le nhau** để vừa báo hiệu rõ đang chỉnh đèn Xanh, vừa giữ đúng quy tắc an toàn không bao giờ 2 tuyến sáng Xanh cùng một thời điểm).
  - **Dòng 1** hiển thị thông số đang chọn chỉnh sửa (`[RED]`, `[GRN]`, `[AMB]`), **Dòng 2** hiển thị tổng quan bộ 3 giá trị nháp hiện tại:
    ```text
    TUNE [RED] : 05s
    R:05 G:03 Y:02  
    ```

### 4.3. Quy tắc kiểm tra ràng buộc thời gian hợp lệ (Validation Rules)

Khi nhấn **`BTN_2` (Confirm/Save)** trong `MODE_TUNING`, hệ thống kiểm tra nghiêm ngặt 2 điều kiện an toàn giao thông:
1. **Phương trình cân bằng chu kỳ bất biến:**
   $$T_{\text{Red}} = T_{\text{Green}} + T_{\text{Amber}}$$
2. **Ngưỡng thời lượng tối thiểu & tối đa mỗi pha:**
   - $T_{\text{Red}} \ge 5\text{s}$, $T_{\text{Green}} \ge 3\text{s}$, $T_{\text{Amber}} \ge 2\text{s}$ (và tối đa $\le 99\text{s}$).

- **Nếu HỢP LỆ**: Hệ thống cập nhật chu kỳ mới, hiển thị `SAVED! R=G+Y OK` trong `1s` (bằng Software Timer, không gây block) rồi tự động khởi động lại chu kỳ `MODE_AUTO` với bộ thời gian mới.
- **Nếu VI PHẠM**: Hệ thống **từ chối lưu**, hiển thị cảnh báo **`ERR: R != G + Y`** (hoặc `ERR: R>=5 G3 Y2` nếu vi phạm ngưỡng tối thiểu) kèm thông số cũ được bảo toàn trên dòng 2 (`KEEP R05 G03 Y02`) trong `2s` trước khi quay về `MODE_AUTO` với chu kỳ cũ an toàn (hoặc người dùng có thể bấm `BTN_1`/`BTN_2`/`BTN_3` ngay trong lúc báo lỗi để sửa lại số giây).
