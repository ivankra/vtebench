# vtebench.c

[vtebench.c](vtebench.c) is a self-contained single-file C port of
[alacritty/vtebench](https://github.com/alacritty/vtebench),
a tool for benchmarking terminal emulator PTY read performance.
It produces the same results as the original Rust project and
has no dependencies besides zlib.

## Disclaimer

This benchmark is not sufficient to get a general understanding of the
performance of a terminal emulator. It lacks support for critical factors like
frame rate or latency. The only factor this benchmark stresses is the speed at
which a terminal reads from the PTY. If you do not understand what this means,
please do not jump to any conclusions from the results of this benchmark.

## Building

```
cc -O2 -o vtebench vtebench.c -lz -lm
```

## Usage

vtebench generates the payloads for all default benchmarks internally, so the
binary is self-contained. Run it inside the terminal under test, with stdout
connected directly to the terminal (never redirected):

```
./vtebench
```

Use `-b`/`--benchmarks` to run only a comma-separated subset, and `--help` to
see all options. `--dump NAME` prints a benchmark's setup and payload without
running it.

## Plotting

vtebench contains a script for automatically plotting results using `gnuplot`.
To do this you first need to output the benchmark results in the `.dat` format:

```
./vtebench --dat results.dat
```

After having generated the `.dat` file, you can then pass it to a script in the
`./gnuplot` directory to generate the SVG plot:

```
./gnuplot/summary.sh results.dat output.svg
```

You can combine any number of results by passing them to the gnuplot script:

```
./gnuplot/summary.sh *.dat output.svg
```

And can plot detailed results using `detailed.sh`:

```
./gnuplot/detailed.sh *.dat output/
```
