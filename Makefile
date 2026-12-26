# Makefile - 2026-12-23 - G. R. Akhtar
# Builds the compiler with any ISO C++14 compiler; 'make test' checks it against
# the recorded cases, 'make library' renews the C library's rows from Compiler-Six.

CXX      ?= g++
CXXFLAGS ?= -std=c++14 -pedantic -Wall -Wextra -Werror -O2
BUILD    := build

# The compiler's own folder, and the five inside it.
FOLDERS  := shalimar shalimar/parser shalimar/sema shalimar/irgen shalimar/interface shalimar/backend
INCLUDES := $(addprefix -I,$(FOLDERS))
SOURCES  := $(wildcard $(addsuffix /*.cpp,$(FOLDERS)))
OBJECTS  := $(patsubst %.cpp,$(BUILD)/%.o,$(SOURCES))
HEADERS  := $(wildcard $(addsuffix /*.h,$(FOLDERS))) shalimar/sema/Library.inc

$(BUILD)/shalimar/%.o: shalimar/%.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# The runtime is Compiler-Six's, in C++14 as it is there. The shortest text of a
# double is RTS6x's, a file outside this project: RTS6X=<path to TI/RTS6x>.
RTS6X           ?= ../TI/RTS6x
RUNTIME         := lib/shmrt-x86_64-linux.a
RUNTIME_SOURCES := $(addprefix runtime/,Failure.cpp Numbers.cpp Array.cpp Console.cpp Runtime.cpp Borrow.cpp Bridge.cpp) \
                   $(sort $(wildcard runtime/wrappers/*.cpp))
RUNTIME_OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(RUNTIME_SOURCES)) $(BUILD)/runtime/shortest.o
RUNTIME_FLAGS   ?= -std=c++14 -Wall -Wextra -Werror -pedantic -O2

all: shalimar.exe $(RUNTIME)

$(RUNTIME): $(RUNTIME_OBJECTS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $(RUNTIME_OBJECTS)

$(BUILD)/runtime/shortest.o: $(RTS6X)/src/stdio/_gride_shortest_double.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(RUNTIME_FLAGS) -c $< -o $@

$(BUILD)/runtime/%.o: runtime/%.cpp $(wildcard runtime/*.h)
	@mkdir -p $(dir $@)
	$(CXX) $(RUNTIME_FLAGS) -c $< -o $@

shalimar.exe: $(OBJECTS)
	$(CXX) -o $@ $(OBJECTS)

test: all
	sh tests/run.sh

# SIX=<path to Compiler-Six>
library:
	sed -e 's/Builtin::Shape::/Builtin::/g' -e 's/nullptr/0/g' -e '1,4d' $(SIX)/src/Library.inc > shalimar/sema/Library.inc

clean:
	rm -rf $(BUILD) lib shalimar.exe

.PHONY: all test library clean
