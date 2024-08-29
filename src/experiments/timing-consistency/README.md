# Timing Consistency Benchmark

## Documentation

### Usage

1. Run the benchmark:

```bash
./build/timing-consistency run-for 10000 1000000 > ./src/experiments/timing-consistency/error.csv
```

2. Analyze the results:

```bash
# Generates graph.png
./src/experiments/timing-consistency/analyze.py
```
