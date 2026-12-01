#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace rpm {

/**
 * @brief Heartbeat struct housing heartbeat components
 */
struct Heartbeat {
    std::uint32_t seq        = 0;
    std::uint32_t uptime_ms  = 0;
    std::uint32_t tx_dropped = 0;
};


/**
 * @brief Parses a heartbeat line and returns a Heartbeat struct
 * 
 * @param[in] line Heartbeat line to parse
 * @return    Heartbeat struct if line is valid, nullopt if malformed heartbeat line
 */
std::optional<Heartbeat> parseHeartbeat(std::string_view line);


 /**
  * @brief Splits a byte stream into lines. Bytes may arrive in any chunking.
  */ 
class LineAssembler {
public:
    explicit LineAssembler(std::size_t max_line = 256) : max_line_(max_line) {}

    /**
     * @brief Feeds bytes and returns every line completed by them, without the '\n', 
     * trailing \r is skipped as well, too long lines are discarded
     * 
     * @param bytes bytes to be processed
     */
     std::vector<std::string> feed(std::string_view bytes);

private:
    /** partial string to be processed fully within fnc feed()1 */
    std::string partial_;
    /** Determines how long the line goes for */
    std::size_t max_line_;
    /** Flag for byte discarding */
    bool        discarding_ = false;
};

/**
 * @brief Tracks heartbeat sequence numbers and classifies each new one.
 */
class SequenceTracker {
public:
    /**
     * @brief Event holds the type of occurence encountered
     */
    enum class Event {
        First,     // first heartbeat seen
        InOrder,   // seq == previous + 1
        Gap,       // one or more heartbeats missing
        Reset,     // Mega restarted (seq back to 0)
        Duplicate, // same or older seq again
    };

    /**
     * @brief Determines the type of Event generated via analysis of byte info
     * 
     * @param[in] seq Sequence Value
     * @return Event enum, signifying the type of Event.
     */
    Event update(std::uint32_t seq);

    /**
     * @brief Returns number of received packages
     * 
     * @return received
     */
    std::uint64_t received() const noexcept { 
        return received_; 
    }
    
    /**
     * @brief Returns lost packages
     * 
     * @return lost
     */
    std::uint64_t lost() const noexcept { 
        return lost_; 
    }

    /**
     * @brief Returns reset count
     * 
     * @return reset
     */
    std::uint64_t resets() const noexcept { 
        return resets_; 
    }

    /**
     * @brief Returns last gap
     * 
     * @return last_gap
     */
    std::uint32_t last_gap() const noexcept { 
        return last_gap_; 
    }

private:
    /** Last obtained Byte */
    std::optional<std::uint32_t> last_;
    /** Received Bytes */
    std::uint64_t                received_  = 0;
    /** Lost Bytes */
    std::uint64_t                lost_      = 0;
    /** Reset Bytes */
    std::uint64_t                resets_    = 0;
    /** Last Gap */
    std::uint32_t                last_gap_  = 0;
};

} // namespace rpm
