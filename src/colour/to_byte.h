#pragma once

// RFC part 02, section 2.3: clamp to 0..1, scale by 255, truncate.
// byte = floor(255 * min(max(value, 0), 1))
unsigned char toByte(double value);
