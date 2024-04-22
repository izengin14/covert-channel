# Covert Channel

## Documentation

### Structure

- `apps/`: example Android applications (Note that these use a separate CMake build system)
  - `Simple-Contacts`: modified [Simple-Contacts](https://github.com/SimpleMobileTools/Simple-Contacts) application
  - `Simple-Notes`: modified [Simple-Notes](https://github.com/SimpleMobileTools/Simple-Notes) application
- `src/`: source code (Uses the top-level CMake build system)
  - `experiments/`: standalone experiments
    - `bandwidth_test.cpp`: bandwidth tester application
    - `transmitter.cpp`: transmitter application
  - `lib/`: library source code
    - `contention_generator.cpp`: contention generator definition
    - `contention_generator.hpp`: contention generator header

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
