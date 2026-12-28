CFLAGS = -std=c99 -W -Wall -O3 -ffast-math
# CFLAGS += -g -fsanitize=address
LDLIBS = -lm
STREAMS = fixed sine bit_plane fax_machine
TRANSFORMS = copy xor bwt
CODERS = copy rle_byte rle_zeros rle_switch freq_varint arithmetic

.PHONY: test info clean

test: $(STREAMS) $(TRANSFORMS) $(CODERS)
	@$(foreach transform,$(TRANSFORMS),\
		echo "==================== Transform: $(transform) ===================="; \
		echo "--- Testing FIXED stream of 100% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 1 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 1 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 99% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.99| ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.99 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 90% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.9 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.9 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 75% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.75 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.75 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 50% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.5 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.5 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 25% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.25 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.25 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 10% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.1 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.1 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 1% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.01| ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0.01 || exit 1; \
		) \
		echo "--- Testing FIXED stream of 0% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fixed v 1234 0 || exit 1; \
		) \
		echo "--- Testing SINE stream with 10 periods ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./sine g 1234 10 | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./sine v 1234 10 || exit 1; \
		) \
		echo "--- Testing BIT_PLANE lena_cdf53.pgm stream ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./bit_plane g lena_cdf53.pgm | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./bit_plane v lena_cdf53.pgm || exit 1; \
		) \
		echo "--- Testing FAX_MACHINE lena_fax.pbm stream ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fax_machine g lena_fax.pbm | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fax_machine v lena_fax.pbm || exit 1; \
		) \
		echo "--- Testing FAX_MACHINE paper.pbm stream ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fax_machine g paper.pbm | ./$(transform) f | ./$(coder) e | ./$(coder) d | ./$(transform) b | ./fax_machine v paper.pbm || exit 1; \
		) \
	)

info: $(STREAMS) $(TRANSFORMS) $(CODERS)
	@$(foreach transform,$(TRANSFORMS),\
		echo "==================== Transform: $(transform) ===================="; \
		echo "--- Testing FIXED stream of 100% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 1    2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 99% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.99 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 90% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.9 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 75% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.75 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 50% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.5 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 25% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.25 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 10% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.1 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 1% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0.01 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FIXED stream of 0% ones ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fixed g 1234 0 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing SINE stream with 10 periods ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./sine g 1234 10 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing BIT_PLANE lena_cdf53.pgm stream ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./bit_plane g lena_cdf53.pgm 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FAX_MACHINE lena_fax.pbm stream ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fax_machine g lena_fax.pbm 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
		echo "--- Testing FAX_MACHINE paper.pbm stream ---"; \
		$(foreach coder,$(CODERS),\
			echo "-------- Coder: $(coder) --------"; \
			./fax_machine g paper.pbm 2> /dev/null | ./$(transform) f 2> /dev/null | ./$(coder) e > /dev/null; \
		) \
	)

$(sort sma $(STREAMS) $(TRANSFORMS) $(CODERS)): %: %.c common.h
	$(CC) $(CFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f sma $(STREAMS) $(TRANSFORMS) $(CODERS)

