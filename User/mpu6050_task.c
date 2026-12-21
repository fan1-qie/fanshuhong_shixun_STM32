/**
 * @file    mpu6050_task.c
 * @brief   FreeRTOS task: read the MPU6050 accelerometer and count steps.
 * @note    Simple shake/step detection, no gait recognition required:
 *          the magnitude of the 3-axis acceleration vector is compared with
 *          a slow baseline. A rising edge above the threshold counts one
 *          step, with a refractory period to reject bounce. The shared
 *          g_steps counter is displayed on the LCD panel.
 */
#include "app_config.h"
#include "bsp_mpu6050.h"
#include <stdio.h>
#include <math.h>

/* step detector tuning */
#define STEP_SAMPLE_MS     20      /* 50 Hz sampling */
#define STEP_THRESHOLD     350     /* magnitude delta above baseline (LSB) */
#define STEP_REFRACTORY_MS 250     /* minimum gap between two counted steps */

volatile uint32_t g_steps = 0;      /* shared with the LCD panel */

void MPU6050_Task(void *arg)
{
    int16_t ax, ay, az;
    int32_t magnitude;
    int32_t baseline;
    int32_t delta;
    uint8_t id;
    uint8_t above;
    uint8_t prev_above;
    uint32_t last_step;
    uint32_t now;
    uint32_t sample_count;
    uint32_t fail_count;
    char buf[96];

    (void)arg;

    id = MPU6050_ReadID();
    sprintf(buf, "MPU6050: WHO_AM_I=0x%02X\r\n", (unsigned int)id);
    LOG(buf);

    baseline    = 16384;   /* ~1 g on a flat, stationary board */
    above       = 0;
    prev_above  = 0;
    last_step   = 0;
    sample_count = 0;
    fail_count  = 0;

    for (;;)
    {
        uint8_t ok = MPU6050_ReadAccel(&ax, &ay, &az);

        if (ok)
        {
            /* |vector| for +/-2 g: ~16384 at rest, grows when shaken */
            magnitude = (int32_t)sqrt((double)ax * ax +
                                      (double)ay * ay +
                                      (double)az * az);

            /* Reject corrupted I2C frames.
             * - all-zero axes / near-zero magnitude: SDA stuck low;
             * - any axis == -32768 (0x8000): bus read out of sync;
             * - two axes simultaneously exactly -1 (0xFFFF): shifted-frame
             *   signature seen while the bus latches up during a shake.
             * Real motion never makes two axes read exactly -1 together. */
            if ((magnitude < 2000) ||
                (ax == -32768) || (ay == -32768) || (az == -32768) ||
                ((ax == -1) && (ay == -1)) ||
                ((ax == -1) && (az == -1)) ||
                ((ay == -1) && (az == -1)))
            {
                ok = 0;
            }
        }

        /* Recover the bus if readings stay invalid for ~1 second (50 samples).
         * A bit-banged I2C line can latch low after a glitch; clocking SCL
         * nine times frees the slave and MPU6050_Init() restores registers. */
        if (ok)
        {
            fail_count = 0;
        }
        else
        {
            fail_count++;
            if (fail_count >= 50)
            {
                MPU6050_Recover();
                fail_count = 0;
                LOG("\r\nMPU: bus recovered, re-initialized\r\n");
            }
        }

        if (ok)
        {
            /* Slowly follow gravity to form a dynamic baseline */
            baseline += (magnitude - baseline) / 32;

            delta = magnitude - baseline;
            prev_above = above;
            above = (delta > STEP_THRESHOLD) ? 1 : 0;

            /* Rising edge: one step, but respect the refractory period */
            if (above && !prev_above)
            {
                now = xTaskGetTickCount();
                if ((now - last_step) >= pdMS_TO_TICKS(STEP_REFRACTORY_MS))
                {
                    g_steps++;
                    last_step = now;
                    sprintf(buf, "STEP: n=%u ax=%d ay=%d az=%d mag=%ld\r\n",
                            (unsigned int)g_steps, (int)ax, (int)ay, (int)az,
                            (long)magnitude);
                    LOG(buf);
                }
            }
        }

        /* One diagnostic line per second: proves I2C liveness even when the
         * sensor is absent, and shows the raw accelerometer values. */
        sample_count++;
        if ((sample_count % 50) == 0)
        {
            id = MPU6050_ReadID();  /* live read: 0x68 = bus healthy, 0x00 = stuck */
            sprintf(buf, "MPU: id=0x%02X ok=%u ax=%d ay=%d az=%d mag=%ld steps=%u\r\n",
                    (unsigned int)id, (unsigned int)ok,
                    (int)ax, (int)ay, (int)az,
                    (long)magnitude, (unsigned int)g_steps);
            LOG(buf);
        }

        vTaskDelay(pdMS_TO_TICKS(STEP_SAMPLE_MS));
    }
}
