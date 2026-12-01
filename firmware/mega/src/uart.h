#ifndef RPM_UART_H
#define RPM_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Initializes the UART with the specified baud rate.
 * 
 * USART0 (the USB serial link to the Pi), 8N1, interrupt-driven transmit.
 * The main loop never waits for the line: bytes go into a ring buffer and the
 * data-register-empty interrupt drains it.
 * 
 * @param baud Baud rate for the UART communication.
 */
 void uart_init(uint32_t baud);

/**
 * @brief Writes data to the UART.
 * 
 * Queue bytes for sending. Returns false (and queues nothing) if the buffer
 * lacks room, so a slow or absent reader can never stall the firmware.
 * 
 * @param data Pointer to the data to be sent.
 * @param len Length of the data to be sent.
 * 
 * @return true if the data was queued, false if the buffer was overfull.
 */
bool uart_write(const uint8_t *data, size_t len);

/**
 * @brief Writes a null-terminated string to the UART.
 * 
 * @param s Pointer to the null-terminated string to be sent.
 * 
 * @return true if the string was queued, false if the buffer was overfull.
 */
bool uart_write_str(const char *s);

/**
 * @brief Returns the number of bytes dropped due to a full transmit buffer.
 * 
 * @return Number of bytes dropped.
 */
uint16_t uart_tx_dropped(void);

#endif
