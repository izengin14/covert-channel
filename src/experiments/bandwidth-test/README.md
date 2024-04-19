# Bandwidth Tester

## Documentation

### Usage

1. Run the bandwidth tester:

```bash
./build/bandwidth_test 32 1024 104857600 > bandwidth.csv
```

2. Run the transmitter (at the same time as the bandwidth tester, but only after the warmup is done):

```bash
# U's will result in an alternating bit pattern
./build/transmitter 4 1073741824 "UUUUU"
```

3. Analyze the results:

```bash
# Generates bandwidth.png
./analyze.py
```
