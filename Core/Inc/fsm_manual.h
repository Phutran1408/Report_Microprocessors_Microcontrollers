#ifndef INC_FSM_MANUAL_H_
#define INC_FSM_MANUAL_H_

#include "global.h"
#include "button.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "lcd.h"

// Sub-states within Manual Mode
#define MAN_INIT            20  // Safe buffer state when switching from Auto to Manual
#define MAN_GREEN1_RED2     21  // Road 1 Green - Road 2 Red
#define MAN_AMBER1_RED2     22  // Road 1 Amber (safe transition) - Road 2 Red
#define MAN_RED1_GREEN2     23  // Road 1 Red - Road 2 Green
#define MAN_RED1_AMBER2     24  // Road 1 Red - Road 2 Amber (safe transition)

void fsm_manual_run(void);

#endif /* INC_FSM_MANUAL_H_ */