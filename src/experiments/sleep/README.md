# Sleep Benchmark

## Documentation

### Usage

1. Run the benchmark:

```bash
./build/sleep for 10000 1000000 > ./src/experiments/sleep/error.csv
```

2. Analyze the results:

```bash
# Generates graph.png
./src/experiments/sleep/analyze.py
```
