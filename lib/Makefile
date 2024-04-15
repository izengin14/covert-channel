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

main: main.o bandwidth_tester.o .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -o main main.o bandwidth_tester.o $(LDFLAGS) $(LIBS)

main.o: main.cpp .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -c main.cpp

bandwidth_tester.o: bandwidth_tester.cpp .ARG~CXXFLAGS
	$(CXX) $(CXXFLAGS) -c bandwidth_tester.cpp

clean:
	rm -f main main.o bandwidth_tester.o

.ARG~%: phony
	@if [[ `cat .ARG~$* 2>&1` != '$($*)' ]]; then echo -n $($*) >.ARG~$*; fi

.PHONY: clean phony