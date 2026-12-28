/*
Arithmetic coding of binary streams

Copyright 2025 Ahmet Inan <xdsopl@gmail.com>
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "common.h"

const int factor = 1024;
const int code_bits = 16;
const int max_value = (1 << code_bits) - 1;
const int first_half = 1 << (code_bits - 1);
const int first_quarter = 1 << (code_bits - 2);
const int last_quarter = first_quarter | first_half;

int putbits(int bit, int follow) {
	if (bit < 0 || follow < 0)
		return -1;
	if (putbit(bit))
		return -1;
	while (follow--)
		if (putbit(!bit))
			return -1;
	return 0;
}

int encode(int bit, int freq) {
	static int follow, lower, upper = max_value;
	if (bit < 0)
		return follow = putbits(lower >= first_quarter, follow + 1);
	int range = upper - lower + 1;
	int point = range * freq;
	int offset = point / factor;
	if (bit)
		lower += offset;
	else
		upper = lower + offset - 1;
	while (1) {
		if (upper < first_half) {
			if ((follow = putbits(0, follow)))
				return -1;
		} else if (lower >= first_half) {
			if ((follow = putbits(1, follow)))
				return -1;
			lower -= first_half;
			upper -= first_half;
		} else if (lower >= first_quarter && upper < last_quarter) {
			++follow;
			lower -= first_quarter;
			upper -= first_quarter;
		} else {
			break;
		}
		lower <<= 1;
		upper <<= 1;
		upper |= 1;
	}
	return 0;
}

int getabit() {
	static int eof_cnt;
	if (eof_cnt > code_bits - 2)
		return -1;
	if (eof_cnt) {
		++eof_cnt;
		return 0;
	}
	int bit = getbit();
	if (bit < 0) {
		eof_cnt = 1;
		return 0;
	}
	return bit;
}

int decode(int freq) {
	static int init, value, lower, upper = max_value;
	if (!init) {
		init = 1;
		for (int i = 0; i < code_bits; ++i) {
			value <<= 1;
			value |= getabit();
		}
	}
	int range = upper - lower + 1;
	int point = range * freq;
	int bit = point < (value - lower + 1) * factor;
	int offset = point / factor;
	if (bit)
		lower += offset;
	else
		upper = lower + offset - 1;
	while (1) {
		if (upper < first_half) {
			// nothing to see here
		} else if (lower >= first_half) {
			value -= first_half;
			lower -= first_half;
			upper -= first_half;
		} else if (lower >= first_quarter && upper < last_quarter) {
			value -= first_quarter;
			lower -= first_quarter;
			upper -= first_quarter;
		} else {
			break;
		}
		lower <<= 1;
		upper <<= 1;
		upper |= 1;
		value <<= 1;
		int ret = getabit();
		if (ret < 0)
			return -1;
		value |= ret;
	}
	return bit;
}

// probability of a zero after having seen the last bits
#define CONTEXT_BITS 6
#define MAX_COUNT 64
static int prob[1 << CONTEXT_BITS], count[1 << CONTEXT_BITS], ctx;

int get_freq() {
	if (!count[ctx])
		return factor / 2;
	int freq = prob[ctx] / (65536 / factor);
	return freq < 1 ? 1 : freq > factor - 1 ? factor - 1 : freq;
}

void update_freq(int bit) {
	if (!count[ctx])
		prob[ctx] = 32768;
	if (count[ctx] < MAX_COUNT)
		++count[ctx];
	// learn fast in the beginning, then slowly forget the past
	prob[ctx] += ((bit ? 0 : 65536) - prob[ctx]) * 2 / (2 * count[ctx] + 1);
	ctx = ((ctx << 1) | bit) & ((1 << CONTEXT_BITS) - 1);
}

int putac(int bit) {
	if (encode(bit, get_freq()))
		return -1;
	if (bit >= 0)
		update_freq(bit);
	return 0;
}

int getac() {
	int bit = decode(get_freq());
	if (bit < 0)
		return -1;
	update_freq(bit);
	return bit;
}

int main(int argc, char **argv) {
	if (argc != 2)
		return 1;
	if (*argv[1] != 'e' && *argv[1] != 'd')
		return 1;
	int enc = *argv[1] == 'e';
	int bytes = getlength();
	if (bytes <= 0)
		return 1;
	putleb128(bytes);
	if (enc) {
		for (int bits = 8 * bytes; bits; --bits)
			putac(getbit());
		putac(-1); // flush
		flush_bits();
	} else {
		allow_eof = 1; // see getabit()
		for (int bits = 8 * bytes; bits; --bits) {
			int bit = getac();
			if (bit < 0)
				return 1;
			putbit(bit);
		}
	}
	if (flush_bytes())
		return 1;
	double change = 100.0 * (bytes_written - bytes_read) / bytes_read;
	fprintf(stderr, "%s: %s %d to %d bytes %+.2f%%\n", argv[0], enc ? "encoded" : "decoded", bytes_read, bytes_written, change);
	return 0;
}

