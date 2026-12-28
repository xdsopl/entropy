/*
Byte based adaptive run length encoding of a stream of bits

Copyright 2025 Ahmet Inan <xdsopl@gmail.com>
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "common.h"

#define MAX_SCORE 16
#define MAX_RESUME 4
static int8_t score[256], resume[256];

int clamp(int value, int max) {
	return value > max ? max : value < -max ? -max : value;
}

int minimum(int byte) {
	if (score[byte] > MAX_SCORE / 2)
		return 1;
	if (score[byte] > -MAX_SCORE / 2)
		return 2;
	return 3;
}

void update_score(int byte, int run) {
	score[byte] = clamp(score[byte] + (run < 3 ? -1 : 3), MAX_SCORE);
}

void update_resume(int byte, int resumed) {
	resume[byte] = clamp(resume[byte] + (resumed ? 1 : -1), MAX_RESUME);
}

static int last = EOF, single;

void update(int byte, int run, int counted) {
	update_score(byte, run);
	if (single)
		update_resume(last, byte == last);
	single = !counted && !single && run == 1 && last != EOF;
	if (counted)
		last = byte;
	else if (!single)
		last = EOF;
}

int resuming() {
	return last != EOF && !single && resume[last] > 0;
}

void resumed(int run) {
	update_resume(last, run > 0);
	if (run > 0)
		update_score(last, run);
	else
		last = EOF;
}

static int left;

int fetch() {
	if (left <= 0)
		return EOF;
	--left;
	return getbyte();
}

void put_run(int byte, int run) {
	while (run--)
		putbyte(byte);
}

void encode(int bytes) {
	left = bytes;
	int next, byte = fetch();
	while (byte != EOF) {
		int run = 1, min = minimum(byte);
		while ((next = fetch()) == byte)
			++run;
		int counted = run >= min;
		put_run(byte, counted ? min : run);
		if (counted)
			putleb128(run - min);
		update(byte, run, counted);
		while (next != EOF && resuming()) {
			putbyte(next);
			run = 0;
			while ((next = fetch()) == last)
				++run;
			putleb128(run);
			resumed(run);
		}
		byte = next;
	}
}

int decode(int bytes) {
	left = bytes;
	int next = EOF, byte = fetch();
	while (byte != EOF) {
		int run = 1, min = minimum(byte);
		while (run < min && (next = fetch()) == byte)
			++run;
		int counted = run == min;
		if (counted) {
			int count = getleb128();
			if (count < 0 || count > left)
				return 1;
			left -= count;
			run += count;
			next = fetch();
		}
		put_run(byte, run);
		update(byte, run, counted);
		while (next != EOF && resuming()) {
			run = getleb128();
			if (run < 0 || run > left)
				return 1;
			left -= run;
			putbyte(next);
			put_run(last, run);
			resumed(run);
			next = fetch();
		}
		byte = next;
	}
	return left > 0;
}

int main(int argc, char **argv) {
	if (argc != 2)
		return 1;
	if (*argv[1] != 'e' && *argv[1] != 'd')
		return 1;
	int enc = *argv[1] == 'e';
	int bytes = getleb128();
	if (bytes <= 0)
		return 1;
	putleb128(bytes);
	if (enc)
		encode(bytes);
	else if (decode(bytes))
		return 1;
	if (flush_bytes())
		return 1;
	double change = 100.0 * (bytes_written - bytes_read) / bytes_read;
	fprintf(stderr, "%s: %s %d to %d bytes %+.2f%%\n", argv[0], enc ? "encoded" : "decoded", bytes_read, bytes_written, change);
	return 0;
}

