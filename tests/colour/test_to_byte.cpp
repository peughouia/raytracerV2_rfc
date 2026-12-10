#include <catch2/catch_test_macros.hpp>
#include "colour/to_byte.h"

// RFC part 02, section 2.3: byte = floor(255 * min(max(c, 0), 1))

TEST_CASE("toByte truncates the scaled value, it does not round", "[colour][to_byte]") {
    // set-1 sky (0.45, 0.62, 0.85): 114.75, 158.1, 216.75
    REQUIRE(toByte(0.45) == 114);
    REQUIRE(toByte(0.62) == 158);
    REQUIRE(toByte(0.85) == 216);
}

TEST_CASE("toByte clamps to 0..1 before scaling", "[colour][to_byte]") {
    // (1.2, 0.5, -0.1): clamped (1, 0.5, 0), scaled (255, 127.5, 0)
    REQUIRE(toByte(1.2) == 255);
    REQUIRE(toByte(0.5) == 127);
    REQUIRE(toByte(-0.1) == 0);
}

TEST_CASE("toByte maps the ends of the range", "[colour][to_byte]") {
    REQUIRE(toByte(0.0) == 0);
    REQUIRE(toByte(1.0) == 255);
}
