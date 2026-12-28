# Entropy coding compression challenge of various Bernoulli distributions

## Coders
The coders here are meant to be useful with binary streams, like those coming from [fax machines](https://en.wikipedia.org/wiki/Fax) or [bit planes](https://en.wikipedia.org/wiki/Bit_plane).
* copy: This is the `do nothing` coder
* rle_byte: Adaptive byte based [run length encoding](https://en.wikipedia.org/wiki/Run-length_encoding). Every byte value learns if a count should follow after one, two or three repetitions and if its runs usually continue after being interrupted by a single other byte. Same algorithm as in [orleis](https://github.com/xdsopl/orleis)
* rle_zeros: We only encode the run length of bits with value zero using adaptive [Rice coding](https://en.wikipedia.org/wiki/Golomb_coding). This means that every bit with the value one gets encoded by a run length of zero zeros.
* rle_switch: We alternate back and forth [run length encoding](https://en.wikipedia.org/wiki/Run-length_encoding) sequences of zeros and ones. This way we only need to encode the run length. We use adaptive [Rice coding](https://en.wikipedia.org/wiki/Golomb_coding) for the lengths while alternating between two contexts.
* freq_varint: Currently the only non-streaming coder. We create a [histogram](https://en.wikipedia.org/wiki/Histogram) of byte values and use that to create a [permutation](https://en.wikipedia.org/wiki/Permutation) that maps frequent values to smaller values and encode those using a [variable length integer code](https://en.wikipedia.org/wiki/Universal_code_(data_compression)).
* arithmetic: We predict the current bit from what usually followed the last six bits and encode it according to that probability via [Arithmetic coding](https://en.wikipedia.org/wiki/Arithmetic_coding)

## Transforms
The transforms here help the coders to perform better by [preconditioning](https://en.wikipedia.org/wiki/Preconditioner) the input.
* copy: This is the `do nothing` transformer
* xor: Xor with the previous bit. This helps breaking up long sequences of ones and turn them into zeros, but creates long sequences of ones when bits alternate, therefore doing the opposite.
* bwt: The [Burrows–Wheeler transform](https://en.wikipedia.org/wiki/Burrows%E2%80%93Wheeler_transform) rearranges the input in a way that creates longer runs. We use a block size of 1024 bits here.

## Conclusion
`rle_switch` is a robust choice when the distribution of zeros and ones can change between extremes but is beaten by `rle_zeros` when zeros dominate and the ones are scattered instead of clustered.
`rle_byte` is a solid choice if we need a simple byte based encoding, as it adapts to the runs in the data and barely inflates when there are none.
Last but not least, arithmetic coding excels at tackling real data like printed text, dithered images and bit planes, where the last bits tell a lot about the next one.

## Testing binary image of dithered lena image:
The binary image was created by applying [Floyd–Steinberg dithering](https://en.wikipedia.org/wiki/Floyd%E2%80%93Steinberg_dithering) to the grayscale image:

![Dithered lena](lena_fax.png)

Dithering makes it possible to bring grayscale pictures to paper using various printing techniques. Unfortunately it also makes it hard to compress, as noise is intentionally introduced:

![./fax_machine g lena_fax.pbm | ./sma 100](lena_fax_sma.png)

| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -0.16%    | -0.47%    | -7.97%    |
| rle_zeros     | +24.26%   | -3.75%    | +4.12%    |
| rle_switch    | -5.77%    | -10.63%   | -24.07%   |
| freq_varint   | -0.20%    | +2.65%    | +4.17%    |
| arithmetic    | -35.08%   | -34.44%   | -28.13%   |

This is a perfect example to show the boosting effect of `bwt` on the run length coders.
Nice to see that `arithmetic` is able to achieve more with this tough data and without any transform, as the last bits already reveal the patterns of the dithering.

## Testing binary image of text:
![one page about quadrature decoders](paper.jpg)

Binary images of text on the other hand are easier to compress:

![./fax_machine g paper.pbm | ./sma 100](paper_sma.png)

| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -88.00%   | -87.81%   | -88.16%   |
| rle_zeros     | -91.27%   | -91.66%   | -91.61%   |
| rle_switch    | -92.27%   | -90.85%   | -92.08%   |
| freq_varint   | -81.23%   | -80.93%   | -80.42%   |
| arithmetic    | -93.49%   | -93.18%   | -92.47%   |

## Testing bit planes from a CDF53 transformed lena image:
The range of values after the transformation was -181 to 213. Inverting the negative values made it possible to store them as a one byte per pixel grayscale [PGM](https://en.wikipedia.org/wiki/Netpbm) image. The signs have been appended to the end of the [lena_cdf53.pgm](lena_cdf53.pgm) file, so the original transformation can be losslessly reconstructed.

![CDF53 transformed lena](lena_cdf53.jpg)

As we go from the most significant to the least significant bit plane, our chances of getting long runs diminishes:

![./bit_plane g lena_cdf53.pgm | ./sma 100](lena_cdf53_sma.png)

The last 1/8 of the plot shows the appended sign bits.

| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -50.40%   | -49.94%   | -48.33%   |
| rle_zeros     | -56.74%   | -53.30%   | -55.51%   |
| rle_switch    | -54.87%   | -52.03%   | -53.13%   |
| freq_varint   | -37.92%   | -32.35%   | -36.29%   |
| arithmetic    | -59.67%   | -58.44%   | -58.53%   |

For bit planes, neither `xor` nor `bwt` improve performance over a plain `copy`.

## Testing a fixed probability of 100% ones (0% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -99.51%   | -99.43%   | -96.09%   |
| rle_zeros     | +0.08%    | -99.51%   | -0.40%    |
| rle_switch    | -99.51%   | -99.51%   | -97.60%   |
| freq_varint   | -87.14%   | -87.06%   | -85.78%   |
| arithmetic    | -99.60%   | -99.43%   | -97.76%   |

This is an example where `xor` helps `rle_zeros` to perform better, while hurting the performance of the other coders.

## Testing a fixed probability of 99% ones (1% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -83.90%   | -81.15%   | -82.11%   |
| rle_zeros     | +0.97%    | -86.00%   | +0.88%    |
| rle_switch    | -90.37%   | -88.51%   | -88.26%   |
| freq_varint   | -82.61%   | -81.72%   | -79.63%   |
| arithmetic    | -91.10%   | -91.10%   | -88.74%   |

Same here, `xor` helps `rle_zeros` but hurts others.

## Testing a fixed probability of 90% ones (10% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | +3.64%    | +2.99%    | +3.04%    |
| rle_zeros     | +8.17%    | -33.25%   | +7.99%    |
| rle_switch    | -40.78%   | -28.96%   | -40.81%   |
| freq_varint   | -38.92%   | -28.56%   | -36.58%   |
| arithmetic    | -50.24%   | -49.11%   | -49.20%   |

## Testing a fixed probability of 75% ones (25% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | +0.65%    | +0.49%    | +0.72%    |
| rle_zeros     | +14.81%   | -0.65%    | +14.94%   |
| rle_switch    | -2.43%    | +6.39%    | -3.51%    |
| freq_varint   | +24.03%   | +43.53%   | +25.64%   |
| arithmetic    | -15.94%   | -11.49%   | -15.42%   |

## Testing a fixed probability of 50% ones (50% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | +0.40%    | +0.16%    | +0.56%    |
| rle_zeros     | +13.35%   | +13.59%   | +13.42%   |
| rle_switch    | +13.59%   | +13.67%   | +13.50%   |
| freq_varint   | +82.69%   | +83.09%   | +81.31%   |
| arithmetic    | +2.75%    | +2.67%    | +2.72%    |

Simply copying the data, also known as `do nothing` works best if we are dealing with a uniform distribution where all symbols have the same probability of occuring. `rle_byte` also shows the property of resisting the urge to inflate the encoding.

## Testing a fixed probability of 25% ones (75% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | +1.05%    | +0.73%    | +0.80%    |
| rle_zeros     | -9.79%    | -0.65%    | -10.14%   |
| rle_switch    | -2.51%    | +5.99%    | -3.75%    |
| freq_varint   | +24.68%   | +43.28%   | +25.32%   |
| arithmetic    | -15.86%   | -11.33%   | -15.58%   |

## Testing a fixed probability of 10% ones (90% zeros):
![./fixed g 1234 0.1 | ./sma 10](fixed.png)
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | +2.18%    | +2.10%    | +2.32%    |
| rle_zeros     | -44.17%   | -30.42%   | -44.01%   |
| rle_switch    | -38.35%   | -25.81%   | -38.10%   |
| freq_varint   | -37.06%   | -27.27%   | -35.62%   |
| arithmetic    | -48.87%   | -48.06%   | -48.08%   |

## Testing a fixed probability of 1% ones (99% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -81.23%   | -79.29%   | -78.12%   |
| rle_zeros     | -89.89%   | -83.82%   | -87.62%   |
| rle_switch    | -88.83%   | -86.57%   | -86.90%   |
| freq_varint   | -82.04%   | -81.31%   | -79.95%   |
| arithmetic    | -89.89%   | -89.81%   | -88.18%   |

## Testing a fixed probability of 0% ones (100% zeros):
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -99.51%   | -99.51%   | -99.44%   |
| rle_zeros     | -99.51%   | -99.51%   | -99.52%   |
| rle_switch    | -99.51%   | -99.51%   | -99.44%   |
| freq_varint   | -87.14%   | -87.14%   | -87.06%   |
| arithmetic    | -99.60%   | -99.60%   | -99.44%   |

## Testing a sinusoidal probability with 10 periods:
![./sine g 1234 10 | ./sma 10](sine.png)
| Coder \ Trans | copy      | xor       | bwt       |
| ------------- | --------- | --------- | --------- |
| copy          | 0%        | 0%        | 0%        |
| rle_byte      | -14.97%   | -14.48%   | -8.23%    |
| rle_zeros     | -13.43%   | -29.61%   | -9.03%    |
| rle_switch    | -33.98%   | -26.46%   | -24.36%   |
| freq_varint   | +7.93%    | +1.78%    | +20.29%   |
| arithmetic    | -34.22%   | -35.03%   | -26.12%   |

The bitstream coming from a [bit plane](https://en.wikipedia.org/wiki/Bit_plane) looks a bit more interesting than this sinusoidal probability but it is good enough to show the strength of `rle_switch` here. `arithmetic` is only slightly better, as the last bits tell little about the next one here.

## References
* Run-length encodings  
Solomon W. Golomb - 1966
* Arithmetic Coding for Data Compression  
Ian H. Witten, Radford M. Neal, and John G. Cleary - 1987
* A Block-sorting Lossless Data Compression Algorithm  
M. Burrows and D.J. Wheeler - 1994

## YouTube
* [Data Compression (Summer 2020) -Lecture 15- Arithmetic Coding II (Infinite Precision in Finite Bits)](https://www.youtube.com/watch?v=WT57qXMpKjQ)
* [COMP526 (Spring 2022) 7-10 §7.10 Inverse BWT](https://www.youtube.com/watch?v=-srE1JQ9uEg)
