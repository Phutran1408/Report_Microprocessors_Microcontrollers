/*
 * scheduler.c
 *
 *  Created on: Nov 14, 2026
 *      Author: Admin
 */


#include "scheduler.h"
#include "main.h"

static sTask SCH_tasks_G[SCH_MAX_TASKS];
static uint32_t SCH_count = 0;
static uint32_t nextTaskID = 1;

static uint32_t Get_New_Task_ID(void) {
    uint32_t id = nextTaskID++;
    if (nextTaskID == 0) nextTaskID = 1;
    return id;
}

void SCH_Init(void) {
    SCH_count = 0;
    for (uint32_t i = 0; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask = 0;
        SCH_tasks_G[i].Delay = 0;
        SCH_tasks_G[i].Period = 0;
        SCH_tasks_G[i].RunMe = 0;
        SCH_tasks_G[i].TaskID = NO_TASK_ID;
    }
}

void SCH_Update(void) {
    if (SCH_count == 0) return;

    if (SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay--;
    }
    if (SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    if (pFunc == 0) {
        return NO_TASK_ID;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (SCH_count >= SCH_MAX_TASKS) {
        __set_PRIMASK(primask);
        return NO_TASK_ID;
    }

    uint32_t pos = 0;
    uint32_t remainingDelay = DELAY;

    while (pos < SCH_count && remainingDelay >= SCH_tasks_G[pos].Delay) {
        remainingDelay -= SCH_tasks_G[pos].Delay;
        pos++;
    }

    if (pos < SCH_count) {
        SCH_tasks_G[pos].Delay -= remainingDelay;
    }

    for (uint32_t i = SCH_count; i > pos; i--) {
        SCH_tasks_G[i] = SCH_tasks_G[i - 1];
    }

    uint32_t assignedID = Get_New_Task_ID();
    SCH_tasks_G[pos].pTask  = pFunc;
    SCH_tasks_G[pos].Delay  = remainingDelay;
    SCH_tasks_G[pos].Period = PERIOD;
    SCH_tasks_G[pos].RunMe  = (pos == 0 && remainingDelay == 0) ? 1 : 0;
    SCH_tasks_G[pos].TaskID = assignedID;

    SCH_count++;
    __set_PRIMASK(primask);
    return assignedID;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    if (taskID == NO_TASK_ID) {
        return 0;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (SCH_count == 0) {
        __set_PRIMASK(primask);
        return 0;
    }

    uint32_t pos = 0;
    while (pos < SCH_count && SCH_tasks_G[pos].TaskID != taskID) {
        pos++;
    }

    if (pos >= SCH_count) {
        __set_PRIMASK(primask);
        return 0;
    }

    if (pos + 1 < SCH_count) {
        SCH_tasks_G[pos + 1].Delay += SCH_tasks_G[pos].Delay;
    }

    for (uint32_t i = pos; i < SCH_count - 1; i++) {
        SCH_tasks_G[i] = SCH_tasks_G[i + 1];
    }

    SCH_count--;
    SCH_tasks_G[SCH_count].pTask = 0;
    SCH_tasks_G[SCH_count].Delay = 0;
    SCH_tasks_G[SCH_count].Period = 0;
    SCH_tasks_G[SCH_count].RunMe = 0;
    SCH_tasks_G[SCH_count].TaskID = NO_TASK_ID;

    __set_PRIMASK(primask);
    return 1;
}

void SCH_Dispatch_Tasks(void) {
    while (SCH_count > 0 && SCH_tasks_G[0].RunMe > 0) {
        sTask currentTask = SCH_tasks_G[0];

        SCH_Delete_Task(currentTask.TaskID);

        /* Wake any co-scheduled task whose relative delay after currentTask is 0 */
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) {
            SCH_tasks_G[0].RunMe = 1;
        }
        __set_PRIMASK(primask);

        if (currentTask.pTask != 0) {
            (*currentTask.pTask)();
        }

        if (currentTask.Period > 0) {
            SCH_Add_Task(currentTask.pTask, currentTask.Period, currentTask.Period);
        }
    }
}

