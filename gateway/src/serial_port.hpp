#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace rpm {

/**
 * @brief SerialPort class for handling serial communication
 * Raw 8N1 serial port. Owns the OS handle.
 * Linux:   serial_port.cpp        (termios), path like "/dev/mega" or "/dev/ttyACM0"
 * Windows: serial_port_win32.cpp  (Win32 COM API), path like "COM3"
 */
class SerialPort {
public:

    /** @brief Constructs a SerialPort object
     * 
     * @param path Path to the serial port device
     * @param baud Baud rate for the serial communication
     */
    SerialPort(const std::string& path, std::uint32_t baud);
    
    ~SerialPort();

    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;
    SerialPort(SerialPort&& other) noexcept;
    SerialPort& operator=(SerialPort&& other) noexcept;



    /**
     * @brief Reads bytes from the serial port into the provided buffer
     * 
     * @param buffer Buffer to read bytes into
     * @param timeout_ms Timeout in milliseconds to wait for data
     * 
     * @return Number of bytes read, 0 on timeout. Throws on I/O errors
     */
    std::size_t readSome(std::span<std::uint8_t> buffer, int timeout_ms);

    /**
     * @brief Drops anything already queued in the OS input buffer
     */
    void flushInput();

    /**
     * @brief deliver Path value of the SerialPort object
     * 
     * @return path value in std::string format
     */
    [[nodiscard]] const std::string& path() const noexcept { return path_; }

private:

    /**
     * @brief Closes the serial port if open. Safe to call multiple times.
    */
    void close() noexcept;

    /** Path value */
    std::string path_;

#if defined(_WIN32) || defined(RPM_DOXYGEN)  // RPM_DOXYGEN: documentation only

    /**
     * @brief Sets the read timeout for the serial port. 
     * 
     * @param timeout_ms Timeout in milliseconds. 
     */
    void setReadTimeout(int timeout_ms);

    /** Windows handle for the serial port. */
    void* handle_ = nullptr;

    /** Hard coded timeout value */
    int timeout_ms_ = -1;   
#endif
#if !defined(_WIN32) || defined(RPM_DOXYGEN)
    int fd_ = -1;
#endif
};

} // namespace rpm
