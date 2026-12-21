/**
 * @file    beep_task.c
 * @brief   Buzzer task: SOS state machine driven by K2 / CMD3 / CMD4 events
 * @note    Queue/notification demo: the task never polls keys; xTaskNotifyWait blocks,
 *          so it consumes no CPU while idle - the key difference from bare-metal polling.
 */
#include "app_config.h"
#include "bsp_beep.h"

typedef struct {
    uint8_t beep_on;
    uint16_t duration;
} MorseStep_t;

static const MorseStep_t sos_seq[] = {
    {1, 100}, {0, 100}, {1, 100}, {0, 100}, {1, 100}, {0, 300},
    {1, 300}, {0, 100}, {1, 300}, {0, 100}, {1, 300}, {0, 300},
    {1, 100}, {0, 100}, {1, 100}, {0, 100}, {1, 100}, {0, 1000}
};
#define SOS_STEPS   (sizeof(sos_seq) / sizeof(MorseStep_t))

void BEEP_Task(void *arg)
{
    uint32_t val;
    uint8_t sos_enable = 0;
    uint8_t manual = 0;         /* 1 = CMD3/CMD4 manual override */
    uint8_t step = 0;
    TickType_t wait;

    (void)arg;
    BEEP_Off();

    for (;;)
    {
        wait = (sos_enable && !manual) ? pdMS_TO_TICKS(sos_seq[step].duration)
                                       : pdMS_TO_TICKS(100);
        if (xTaskNotifyWait(0, 0xFFFFFFFFUL, &val, wait) == pdTRUE)
        {
            switch (val)
            {
            case NOTIFY_SOS_ON:
            case NOTIFY_BEEP_TOGGLE:
                sos_enable = !sos_enable;
                manual = 0;
                step = 0;
                if (!sos_enable) BEEP_Off();
                break;
            case NOTIFY_SOS_OFF:
                sos_enable = 0;
                manual = 0;
                BEEP_Off();
                break;
            case NOTIFY_CMD3:
                sos_enable = 0;
                manual = 1;
                BEEP_On();
                break;
            case NOTIFY_CMD4:
                sos_enable = 0;
                manual = 1;
                BEEP_Off();
                break;
            default:
                break;
            }
        }

        if (!manual)
        {
            if (sos_enable)
            {
                if (sos_seq[step].beep_on) BEEP_On();
                else                      BEEP_Off();
                step++;
                if (step >= SOS_STEPS) step = 0;
            }
            else
            {
                BEEP_Off();
            }
        }
    }
}
