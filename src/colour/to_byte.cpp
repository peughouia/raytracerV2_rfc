#include "colour/to_byte.h"
#include <cmath>

unsigned char toByte(double value) {
    // Written so that NaN falls into the first branch, never into the cast.
    if (!(value > 0.0)) {
        return 0;
    }
    if (value >= 1.0) {
        return 255;
    }
    return static_cast<unsigned char>(std::floor(255.0 * value));
}
