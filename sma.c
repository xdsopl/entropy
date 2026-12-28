/*
Print simple moving average of popcnt

Copyright 2025 Ahmet Inan <xdsopl@gmail.com>
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "common.h"

int popcnt(int x) {
	int cnt = 0;
	while (x) {
		++cnt;
		x &= x-1;
	}
	return cnt;
}

int main(int argc, char **argv) {
	if (argc != 2)
		return 1;
	int len = atoi(argv[1]);
	if (len <= 0 || len >= 1024)
		return 1;
	double factor = 1.0 / (8 * len);
	int bytes = getleb128();
	if (bytes <= 0)
		return 1;
	while (bytes--)
		printf("%f\n", factor * sma(popcnt(getbyte()), len));
	if (flush_bytes())
		return 1;
	fprintf(stderr, "%s: read %d bytes\n", argv[0], bytes_read);
	return 0;
}

