# Transmitter

## Documentation

### Usage

1. Run the bandwidth tester:

```bash
./build/bandwidth-test copy 0 32 1024 104857600 > ./src/experiments/transmitter/bandwidth.csv
```

2. Run the transmitter (at the same time as the bandwidth tester, but only after the warmup is done):

```bash
# U's will result in an alternating bit pattern
./build/transmitter copy 0 4 1073741824 "UUUUUUUUUUUUUUUUUUUU"
```

3. Analyze the results:

```bash
# Generates bandwidth.png
./src/experiments/transmitter/analyze.py
```
