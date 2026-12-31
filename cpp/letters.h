// A 5 x 7 dot alphabet. Each letter is 7 rows, each row is 5 dots, written as two hex digits.
#pragma once
#include <cstring>

inline const char* LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+";
inline const char* LETTER_ROWS =
    "0e11111f1111111e11111e11111e0e11101010110e1e11111111111e1f10101e10101f1f10101e1010100e11101711110e"
    "1111111f1111110e04040404040e0702020202120c111214181412111010101010101f111b151511111111191513111111"
    "0e11111111110e1e11111e1010100e11111115120d1e11111e1412110f10100e01011e1f0404040404041111111111110e"
    "11111111110a0411111115151b1111110a040a111111110a040404041f01020408101f0e11131519110e040c040404040e"
    "0e11010608101f1e01010e01011e02060a121f02021f101e0101110e0e10101e11110e1f0102040808080e11110e11110e"
    "0e11110f01010e0004041f040400";

inline bool has_letter(char c) { return c && strchr(LETTERS, c); }

// Is the dot at column x (0 to 4), row y (0 to 6) of this letter on?
inline bool letter_dot(char c, int x, int y) {
    if (!has_letter(c)) return false;
    const char* p = LETTER_ROWS + ((strchr(LETTERS, c) - LETTERS) * 7 + y) * 2;
    auto hex = [](char h) { return h <= '9' ? h - '0' : h - 'a' + 10; };
    return (hex(p[0]) * 16 + hex(p[1])) >> (4 - x) & 1;
}
