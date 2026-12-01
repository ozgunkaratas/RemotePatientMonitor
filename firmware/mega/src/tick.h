#ifndef RPM_TICK_H
#define RPM_TICK_H

#include <stdint.h>

/**
 * @brief Initializes the tick timer to generate interrupts at 1 kHz.
 */
void tick_init(void);

/**
 * @brief Returns the number of milliseconds since tick_init() was called.
 * 
 * @return Number of milliseconds since tick_init() was called.
 */
uint32_t tick_ms(void);

#endif
