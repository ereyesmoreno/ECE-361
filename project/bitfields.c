/*
 * bitfields.c: ECE 361, Fall 2026, Project 23: Grain dryer
 * Implementation of set_field and get_field using safe shift widths for
 * 32-bit words.
 */

#include "bitfields.h"

uint32_t set_field(uint32_t word, unsigned msb, unsigned lsb, uint32_t val) {
    if (msb >= 32u || lsb >= 32u || msb < lsb) {
        return word;
    }

    unsigned width = msb - lsb + 1u;
    uint32_t field_mask = (width == 32u) ? 0xFFFFFFFFu : ((1u << width) - 1u);
    uint32_t cleared = word & ~(field_mask << lsb);
    uint32_t inserted = (val & field_mask) << lsb;

    return cleared | inserted;
}

uint32_t get_field(uint32_t word, unsigned msb, unsigned lsb) {
    if (msb >= 32u || lsb >= 32u || msb < lsb) {
        return 0u;
    }

    unsigned width = msb - lsb + 1u;
    uint32_t field_mask = (width == 32u) ? 0xFFFFFFFFu : ((1u << width) - 1u);

    return (word >> lsb) & field_mask;
}