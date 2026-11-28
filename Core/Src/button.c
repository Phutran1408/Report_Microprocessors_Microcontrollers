#include "button.h"

// Mảng ánh xạ Port và Pin tương ứng với 5 nút nhấn
// LƯU Ý: Đảm bảo trong file .ioc bạn đã đặt User Label tương ứng là BTN_1, BTN_2, BTN_3, BTN_4, B1 (nút USER)
static GPIO_TypeDef* button_ports[NUM_BUTTONS] = {
    BTN_1_GPIO_Port,
    BTN_2_GPIO_Port,
    BTN_3_GPIO_Port,
    BTN_4_GPIO_Port,
    B1_GPIO_Port
};

static uint16_t button_pins[NUM_BUTTONS] = {
    BTN_1_Pin,
    BTN_2_Pin,
    BTN_3_Pin,
    BTN_4_Pin,
    B1_Pin
};

// 3 thanh ghi đệm phục vụ chống rung đa tầng (Debouncing)
static uint8_t KeyReg0[NUM_BUTTONS];
static uint8_t KeyReg1[NUM_BUTTONS];
static uint8_t KeyReg2[NUM_BUTTONS];

// Thanh ghi lưu trạng thái ổn định trước đó để bắt sườn nhấn
static uint8_t KeyReg3[NUM_BUTTONS];

// Trạng thái nghỉ thực tế lúc khởi động của từng chân (tự động thích ứng Active-LOW & Active-HIGH)
static uint8_t button_idle_state[NUM_BUTTONS];

// Bộ đếm thời gian nhấn giữ và các cờ sự kiện
static uint16_t press_timer[NUM_BUTTONS];
static uint8_t flag_pressed[NUM_BUTTONS];
static uint8_t flag_long_pressed[NUM_BUTTONS];

/**
 * @brief Khởi tạo trạng thái mặc định cho tất cả các nút nhấn
 */
void button_init(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        uint8_t idle = (uint8_t)HAL_GPIO_ReadPin(button_ports[i], button_pins[i]);
        button_idle_state[i] = idle;

        KeyReg0[i] = idle;
        KeyReg1[i] = idle;
        KeyReg2[i] = idle;
        KeyReg3[i] = idle;
        
        press_timer[i] = 0;
        flag_pressed[i] = 0;
        flag_long_pressed[i] = 0;
    }
}

/**
 * @brief Hàm đọc và chống rung nút nhấn (Chạy định kỳ 10ms trong Scheduler)
 */
void button_reading(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        // Dịch chuyển dữ liệu qua 3 tầng lọc
        KeyReg0[i] = KeyReg1[i];
        KeyReg1[i] = KeyReg2[i];
        KeyReg2[i] = (uint8_t)HAL_GPIO_ReadPin(button_ports[i], button_pins[i]);

        // Chỉ xử lý khi 3 lần đọc liên tiếp (30ms) cho kết quả giống nhau (đã hết rung)
        if ((KeyReg0[i] == KeyReg1[i]) && (KeyReg1[i] == KeyReg2[i])) {
            uint8_t is_active = (KeyReg2[i] != button_idle_state[i]) ? 1U : 0U;

            // Trường hợp 1: Trạng thái nút vừa thay đổi so với trạng thái ổn định trước đó
            if (KeyReg3[i] != KeyReg2[i]) {
                KeyReg3[i] = KeyReg2[i];

                if (is_active) {
                    // Phát hiện sườn nhấn xuống -> Bật cờ nhấn thường và reset bộ đếm giữ
                    flag_pressed[i] = 1;
                    press_timer[i] = LONG_PRESS_TIME;
                } else {
                    // Nút được nhả ra -> Xóa cờ nhấn giữ
                    flag_long_pressed[i] = 0;
                }
            } 
            // Trường hợp 2: Nút vẫn đang được giữ nguyên trạng thái
            else {
                if (is_active) {
                    if (press_timer[i] > 0) {
                        press_timer[i]--;
                        if (press_timer[i] == 0) {
                            // Đã giữ đủ 1 giây -> Bật cờ nhấn giữ
                            flag_long_pressed[i] = 1;
                            // Nạp lại thời gian lặp để tự động kích hoạt mỗi 200ms nếu tiếp tục giữ
                            press_timer[i] = REPEAT_PRESS_TIME; 
                        }
                    }
                }
            }
        }
    }
}

/**
 * @brief Kiểm tra xem nút có vừa được nhấn một lần không (Tự động xóa cờ sau khi đọc)
 * @param index: Chỉ số nút (BTN_1, BTN_2, ...)
 * @return 1 nếu có nhấn, 0 nếu không
 */
uint8_t isButtonPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flag_pressed[index] == 1) {
        flag_pressed[index] = 0; // Xóa cờ ngay để tránh xử lý lặp lại nhiều lần
        return 1;
    }
    return 0;
}

/**
 * @brief Kiểm tra xem nút có đang được nhấn giữ lâu không (Tự động xóa cờ sau khi đọc)
 * @param index: Chỉ số nút (BTN_1, BTN_2, ...)
 * @return 1 nếu đang nhấn giữ, 0 nếu không
 */
uint8_t isButtonLongPressed(uint8_t index) {
    if (index >= NUM_BUTTONS) return 0;
    if (flag_long_pressed[index] == 1) {
        flag_long_pressed[index] = 0;
        return 1;
    }
    return 0;
}

/**
 * @brief Xóa toàn bộ cờ nút nhấn (Dùng khi chuyển chế độ FSM để tránh dính phím thừa)
 */
void button_clear_flags(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        flag_pressed[i] = 0;
        flag_long_pressed[i] = 0;
    }
}