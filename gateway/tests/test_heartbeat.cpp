// Unit tests for the phase 0 heartbeat parsing. No framework yet: each CHECK
// prints the failing expression and the test exits non-zero.
// Verifies: SYS-021 (gap detection), SYS-023 (ignore malformed lines).

#include <cstdio>
#include <string>

#include "heartbeat.hpp"


namespace rpm::tests {

int g_failures = 0;

#define CHECK(expr)                                                              \
    do {                                                                         \
        if (!(expr)) {                                                           \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, \
                         #expr);                                                 \
            ++g_failures;                                                        \
        }                                                                        \
    } while (0)

/**
 * @brief Test checks if heartbeat line has all constituent parts
 */   
void parseValidLine()
{
    const auto hb = rpm::parseHeartbeat("HB seq=42 uptime_ms=4200 drop=0");
    CHECK(hb.has_value());
    CHECK(hb->seq == 42U);
    CHECK(hb->uptime_ms == 4200U);
    CHECK(hb->tx_dropped == 0U);
}

/**
 * @brief Test checks whether heartbeat line is malformed or not 
 */
void parseRejectsMalformedLines()
{
    CHECK(!rpm::parseHeartbeat(""));
    CHECK(!rpm::parseHeartbeat("HB"));
    CHECK(!rpm::parseHeartbeat("seq=1 uptime_ms=2 drop=0"));         // no prefix
    CHECK(!rpm::parseHeartbeat("HB seq=1 uptime_ms=2"));             // missing field
    CHECK(!rpm::parseHeartbeat("HB seq=x uptime_ms=2 drop=0"));      // not a number
    CHECK(!rpm::parseHeartbeat("HB seq=1 uptime_ms=2 drop=0 junk")); // trailing data
    CHECK(!rpm::parseHeartbeat("HB seq=99999999999 uptime_ms=2 drop=0")); // overflow
    CHECK(!rpm::parseHeartbeat("me=12 uptime_ms=4200 drop=0"));      // half line after reset
}

/**
 * @brief assembler checks for various placements
 */
void assemblerHandlesAnyChunking()
{
    rpm::LineAssembler a;
    CHECK(a.feed("HB seq=1 up").empty());
    const auto lines = a.feed("time_ms=100 drop=0\r\nHB seq=2 uptime_ms=200 drop=0\nHB");
    CHECK(lines.size() == 2U);
    CHECK(lines.at(0) == "HB seq=1 uptime_ms=100 drop=0");
    CHECK(lines.at(1) == "HB seq=2 uptime_ms=200 drop=0");
    const auto rest = a.feed(" seq=3 uptime_ms=300 drop=0\n");
    CHECK(rest.size() == 1U && rest.at(0) == "HB seq=3 uptime_ms=300 drop=0");
}

/**
 * @brief assembler checks if line is too long
 */
void assemblerDiscardsOverlongLines()
{
    rpm::LineAssembler a(8);
    const auto lines = a.feed("0123456789ABCDEF\nshort\n");
    CHECK(lines.size() == 1U);
    CHECK(lines.at(0) == "short");
}

/**
 * @brief Sequences are being tested
 */
void trackerClassifiesSequences()
{
    using Ev = rpm::SequenceTracker::Event;
    rpm::SequenceTracker t;
    CHECK(t.update(5) == Ev::First);
    CHECK(t.update(6) == Ev::InOrder);
    CHECK(t.update(9) == Ev::Gap);
    CHECK(t.last_gap() == 2U);
    CHECK(t.update(9) == Ev::Duplicate);
    CHECK(t.update(7) == Ev::Duplicate);
    CHECK(t.update(10) == Ev::InOrder);  // duplicates did not rewind the tracker
    CHECK(t.update(0) == Ev::Reset);
    CHECK(t.update(1) == Ev::InOrder);
    CHECK(t.received() == 8U);
    CHECK(t.lost() == 2U);
    CHECK(t.resets() == 1U);
}

} // namespace rpm::tests

/**
 * @brief Unit tests for heartbeat.hpp
 */
int main()
{
    rpm::tests::parseValidLine();
    rpm::tests::parseRejectsMalformedLines();
    rpm::tests::assemblerHandlesAnyChunking();
    rpm::tests::assemblerDiscardsOverlongLines();
    rpm::tests::trackerClassifiesSequences();

    if (rpm::tests::g_failures != 0) {
        std::fprintf(stderr, "%d check(s) failed\n", rpm::tests::g_failures);
        return 1;
    }
    std::printf("all heartbeat tests passed\n");
    return 0;
}
