/*
 * bitfields.h: ECE 361, Fall 2026, Project 23: Grain dryer
 * Bit-field insertion and extraction helpers (HW1 set_field / get_field)
 * for status words and LEDs.
 */

#ifndef BITFIELDS_H
#define BITFIELDS_H

#include <stdint.h>

/*
 * Takes: 32-bit word, inclusive bit range msb >= lsb (0..31), and field value val.
 * Returns: word with bits [msb:lsb] replaced by the low (msb - lsb + 1) bits
 *          of val; returns word unchanged if msb >= 32, lsb >= 32, or msb < lsb.
 */
uint32_t set_field(uint32_t word, unsigned msb, unsigned lsb, uint32_t val);

/*
 * Takes: 32-bit word and inclusive bit range msb >= lsb (0..31).
 * Returns: bits [msb:lsb] of word, shifted down to bit 0; 0 if msb >= 32,
 *          lsb >= 32, or msb < lsb.
 */
uint32_t get_field(uint32_t word, unsigned msb, unsigned lsb);

#endif /* BITFIELDS_H */