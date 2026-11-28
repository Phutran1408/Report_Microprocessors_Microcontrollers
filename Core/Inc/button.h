#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include "main.h"
#include <stdint.h>

// Số lượng nút nhấn: 4 nút ngoài (D7-D10) + 1 nút USER trên board (PC13)
#define NUM_BUTTONS             5

// Mức logic khi nút được nhấn (Cập nhật lại sau khi test Step 3.3)
// Thường các module nút bấm GROVE kéo lên sẵn nên khi nhấn sẽ là mức 0 (GPIO_PIN_RESET)
#define BUTTON_PRESSED_STATE    GPIO_PIN_RESET
#define BUTTON_RELEASED_STATE   GPIO_PIN_SET

// Thời gian quy định (tính theo số lần quét 10ms)
#define LONG_PRESS_TIME         100     // 100 * 10ms = 1000ms (1 giây)
#define REPEAT_PRESS_TIME       20      // 20 * 10ms = 200ms (tốc độ lặp khi giữ lì nút)

// Định danh các nút theo 2 module 2-nút-nhấn (Board 1: D7-D8 | Board 2: D9-D10)
typedef enum {
    BTN_1 = 0,      // D7  (Board 1 - Trái): Chuyển chế độ (Auto->Manual->Tuning) / Chọn pha chỉnh
    BTN_2 = 1,      // D8  (Board 1 - Phải): Xác nhận Lưu (Tuning) / Thoát về Auto (Manual)
    BTN_3 = 2,      // D9  (Board 2 - Trái): Giảm (-1s) trong Tuning / Bật Xanh Tuyến 1 trong Manual
    BTN_4 = 3,      // D10 (Board 2 - Phải): Tăng (+1s) trong Tuning / Bật Xanh Tuyến 2 trong Manual
    BTN_USER = 4    // PC13 (Nút xanh trên Nucleo): Chuyển nhanh Mode / Hủy chỉnh sửa
} ButtonIndex_t;

// Các hàm API cung cấp cho tầng FSM
void button_init(void);
void button_reading(void); // Hàm này sẽ được add vào O(1) Scheduler chạy mỗi 10ms
uint8_t isButtonPressed(uint8_t index);
uint8_t isButtonLongPressed(uint8_t index);
void button_clear_flags(void);

#endif /* INC_BUTTON_H_ */