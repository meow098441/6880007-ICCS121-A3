#include "hamming16.h"

uint16_t extendedHammingEncode(uint16_t data) {
    uint16_t code = 0;
    int p1, p2, p4, p8, overall, i;

    int d0  = (data >> 0)  & 1;
    int d1  = (data >> 1)  & 1;
    int d2  = (data >> 2)  & 1;
    int d3  = (data >> 3)  & 1;
    int d4  = (data >> 4)  & 1;
    int d5  = (data >> 5)  & 1;
    int d6  = (data >> 6)  & 1;
    int d7  = (data >> 7)  & 1;
    int d8  = (data >> 8)  & 1;
    int d9  = (data >> 9)  & 1;
    int d10 = (data >> 10) & 1;

    code |= d0  << 2;
    code |= d1  << 4;
    code |= d2  << 5;
    code |= d3  << 6;
    code |= d4  << 8;
    code |= d5  << 9;
    code |= d6  << 10;
    code |= d7  << 11;
    code |= d8  << 12;
    code |= d9  << 13;
    code |= d10 << 14;

    p1 = d0 ^ d1 ^ d3 ^ d4 ^ d6 ^ d8 ^ d10;
    p2 = d0 ^ d2 ^ d3 ^ d5 ^ d6 ^ d9 ^ d10;
    p4 = d1 ^ d2 ^ d3 ^ d7 ^ d8 ^ d9 ^ d10;
    p8 = d4 ^ d5 ^ d6 ^ d7 ^ d8 ^ d9 ^ d10;

    code |= p1 << 0;
    code |= p2 << 1;
    code |= p4 << 3;
    code |= p8 << 7;

    overall = 0;
    for (i = 0; i < 15; i++)
        overall ^= (code >> i) & 1;
    code |= overall << 15;

    return code;
}

uint16_t extendedHammingDecode(uint16_t code, int *errorPos) {
    uint16_t correctedCode = code;
    int syndrome = 0;
    int s1, s2, s4, s8;
    int overallComputed, storedOverall, parityMatch;
    uint16_t data = 0;
    int i;

    s1 = ((code>>0)&1) ^ ((code>>2)&1) ^ ((code>>4)&1) ^ ((code>>6)&1) ^
         ((code>>8)&1) ^ ((code>>10)&1) ^ ((code>>12)&1) ^ ((code>>14)&1);
    s2 = ((code>>1)&1) ^ ((code>>2)&1) ^ ((code>>5)&1) ^ ((code>>6)&1) ^
         ((code>>9)&1) ^ ((code>>10)&1) ^ ((code>>13)&1) ^ ((code>>14)&1);
    s4 = ((code>>3)&1) ^ ((code>>4)&1) ^ ((code>>5)&1) ^ ((code>>6)&1) ^
         ((code>>11)&1) ^ ((code>>12)&1) ^ ((code>>13)&1) ^ ((code>>14)&1);
    s8 = ((code>>7)&1) ^ ((code>>8)&1) ^ ((code>>9)&1) ^ ((code>>10)&1) ^
         ((code>>11)&1) ^ ((code>>12)&1) ^ ((code>>13)&1) ^ ((code>>14)&1);

    syndrome = (s8 << 3) | (s4 << 2) | (s2 << 1) | s1;

    overallComputed = 0;
    for (i = 0; i < 15; i++)
        overallComputed ^= (code >> i) & 1;
    storedOverall = (code >> 15) & 1;
    parityMatch = (overallComputed == storedOverall);

    if (syndrome == 0 && parityMatch) {
        *errorPos = 0;
    } else if (syndrome == 0 && !parityMatch) {
        *errorPos = 16;
        correctedCode ^= (uint16_t)(1 << 15);
    } else if (syndrome != 0 && !parityMatch) {
        *errorPos = syndrome;
        correctedCode ^= (uint16_t)(1 << (syndrome - 1));
    } else {
        *errorPos = -1;
    }

    data |= ((correctedCode >> 2)  & 1) << 0;
    data |= ((correctedCode >> 4)  & 1) << 1;
    data |= ((correctedCode >> 5)  & 1) << 2;
    data |= ((correctedCode >> 6)  & 1) << 3;
    data |= ((correctedCode >> 8)  & 1) << 4;
    data |= ((correctedCode >> 9)  & 1) << 5;
    data |= ((correctedCode >> 10) & 1) << 6;
    data |= ((correctedCode >> 11) & 1) << 7;
    data |= ((correctedCode >> 12) & 1) << 8;
    data |= ((correctedCode >> 13) & 1) << 9;
    data |= ((correctedCode >> 14) & 1) << 10;

    return data;
}

uint16_t introduceError(uint16_t code, int bitPos) {
    return code ^ (1 << (bitPos - 1));
}