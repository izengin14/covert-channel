DEBUG ?= 0

ifeq ($(DEBUG), 1)
	CFLAGS_BASE += -g
	CXXFLAGS_BASE += -g
else
	CFLAGS_BASE += -Ofast
	CXXFLAGS_BASE += -Ofast
endif

CC=clang
CXX=clang++
CFLAGS=$(CFLAGS_BASE) -march=native -mtune=native -std=c17 -Wall -Wextra -Wpedantic -Werror -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function -Wno-unused-value
CXXFLAGS=$(CXXFLAGS_BASE) -march=native -mtune=native -std=c++17 -Wall -Wextra -Wpedantic -Werror -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function -Wno-unused-value
LDFLAGS=-lm
LIBS=-lm

all: build bandwidth_test transmitter

build:
	mkdir -p bin

bandwidth_test: bandwidth_test.o contention_generator.o .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -o bin/bandwidth_test bin/bandwidth_test.o bin/contention_generator.o $(LDFLAGS) $(LIBS)

bandwidth_test.o: src/bandwidth_test.cpp .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -o bin/bandwidth_test.o -c src/bandwidth_test.cpp

transmitter: transmitter.o contention_generator.o .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -o bin/transmitter bin/transmitter.o bin/contention_generator.o $(LDFLAGS) $(LIBS)

transmitter.o: src/transmitter.cpp .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -o bin/transmitter.o -c src/transmitter.cpp

contention_generator.o: src/contention_generator.cpp .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -o bin/contention_generator.o -c src/contention_generator.cpp

clean:
	rm -rf bin

.ARG~%: phony
	@if [[ `cat bin/.ARG~$* 2>&1` != '$($*)' ]]; then echo -n $($*) >bin/.ARG~$*; fi

.PHONY: clean phony