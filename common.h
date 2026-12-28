/*
Common functions

Copyright 2025 Ahmet Inan <xdsopl@gmail.com>
*/

#pragma once

unsigned xorshift32() {
	static unsigned y = 2463534242;
	y ^= y << 13;
	y ^= y >> 17;
	y ^= y << 5;
	return y;
}

int sma(int val, int len) {
	static int hist[1024];
	static int pos, sum;
	sum += val - hist[pos];
	hist[pos] = val;
	if (++pos >= len)
		pos = 0;
	return sum;
}

static int bytes_read;
static int bytes_written;
static int allow_eof;

int getbyte() {
	int byte = getchar();
	if (byte == EOF) {
		if (allow_eof)
			return -1;
		fprintf(stderr, "reached end of stream\n");
		exit(1);
	}
	++bytes_read;
	return byte;
}

int putbyte(int byte) {
	if (EOF == putchar(byte & 255)) {
		fprintf(stderr, "could not write to stream\n");
		exit(1);
	}
	++bytes_written;
	return 0;
}

int flush_bytes() {
	if (fflush(stdout) || ferror(stdout)) {
		fprintf(stderr, "could not write to stream\n");
		return 1;
	}
	return 0;
}

int getleb128() {
	int byte, shift = 0, value = 0;
	while ((byte = getbyte()) >= 128) {
		if (shift >= 28)
			return -1;
		value |= (byte & 127) << shift;
		shift += 7;
	}
	if (byte < 0 || (shift >= 28 && byte > 7))
		return -1;
	return value | (byte << shift);
}

// for coders and transforms counting bits
int getlength() {
	int bytes = getleb128();
	if (bytes > 2147483647 / 8) {
		fprintf(stderr, "stream too long\n");
		return -1;
	}
	return bytes;
}

int putleb128(int value) {
	while (value >= 128) {
		if (putbyte((value & 127) | 128))
			return -1;
		value >>= 7;
	}
	return putbyte(value);
}

int getbit() {
	static int acc, cnt;
	if (!cnt) {
		int byte = getbyte();
		if (byte < 0)
			return -1;
		acc = byte;
		cnt = 8;
	}
	int bit = acc & 1;
	acc >>= 1;
	cnt -= 1;
	return bit;
}

int putbit(int bit) {
	static int acc, cnt;
	if (bit < 0) {
		if (cnt) {
			if (putbyte(acc))
				return -1;
			cnt = 0;
			acc = 0;
		}
		return 0;
	}
	acc |= !!bit << cnt++;
	if (cnt >= 8) {
		cnt -= 8;
		int byte = acc;
		acc >>= 8;
		if (putbyte(byte))
			return -1;
	}
	return 0;
}

int flush_bits() {
	return putbit(-1);
}

int write_bits(int bits, int num) {
	for (int i = 0; i < num; ++i)
		if (putbit((bits >> i) & 1))
			return -1;
	return 0;
}

int read_bits(int *bits, int num) {
	int acc = 0;
	for (int i = 0; i < num; ++i) {
		int bit = getbit();
		if (bit < 0)
			return -1;
		acc |= bit << i;
	}
	*bits = acc;
	return 0;
}

