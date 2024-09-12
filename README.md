# Covert Channel

## Documentation

### Structure

- `apps/`: example Android applications (Note that these use a separate CMake build system)
  - `Simple-Contacts`: modified [Simple-Contacts](https://github.com/SimpleMobileTools/Simple-Contacts) application
  - `Simple-Notes`: modified [Simple-Notes](https://github.com/SimpleMobileTools/Simple-Notes) application
- `src/`: source code (Uses the top-level CMake build system)
  - `experiments/`: standalone experiments
    - `receiver`: receiver application
      - `main.cpp` receiver application entry point
    - `timing-consistency`: timing consistency benchmark
      - `main.cpp` timing consistency benchmark entry point
    - `transmitter/`: transmitter application
      - `main.cpp` transmitter application entry point
  - `lib/`: library source code
    - `contention_generator.cpp`: contention generator implementation
    - `contention_generator.hpp`: contention generator definition
    - `precise_sleep.cpp`: precise sleep implementation
    - `precise_sleep.hpp`: precise sleep definition

### Setup

1. Build everything:

```bash
cmake -S . -B build
cmake --build build --parallel
```

2. Setup the analysis environment:

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```
