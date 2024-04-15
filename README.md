# Covert Channel Library

## Documentation

### Setup

1. Build the library:

```bash
make
```

2. Setup the analysis environment:

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

### Usage

1. Run the bandwidth tester:

```bash
./bin/bandwidth_test 32 1024 104857600 > bandwidth.csv
```

2. Run the transmitter (at the same time as the bandwidth tester, but only after the warmup is done):

```bash
# U's will result in an alternating bit pattern
./bin/transmitter 4 1073741824 "UUUUU"
```

3. Analyze the results:

```bash
# Generates bandwidth.png
./analyze.py
```

### Structure

* `bandwidth_test.cpp`: bandwidth tester application
* `transmitter.cpp`: transmitter application
* `contention_generator.cpp`: contention generator definition
* `contention_generator.hpp`: contention generator header