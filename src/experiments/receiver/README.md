# Receiver

## Documentation

### Usage

1. Run the receiver:

```bash
./build/receiver copy 0 32 1024 104857600 > ./src/experiments/receiver/bandwidth.csv
```

2. Run the transmitter (at the same time as the receiver, but only after the warmup is done):

```bash
# U's will result in an alternating bit pattern
./build/transmitter copy 0 4 1073741824 "UUUUUUUUUUUUUUUUUUUU"
```

3. Analyze the results:

```bash
# Generates graph.png
./src/experiments/receiver/analyze.py
```
