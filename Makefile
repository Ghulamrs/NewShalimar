# Makefile - 2026-12-23 - G. R. Akhtar
# Builds the compiler with any ISO C++14 compiler; 'make test' checks it against
# the recorded cases, 'make library' renews the C library's rows from Compiler-Six.

CXX      ?= g++
CXXFLAGS ?= -std=c++14 -pedantic -Wall -Wextra -Werror -O2
BUILD    := build

# The modules, and for each the modules whose headers it may include. A module
# is compiled with those folders alone on its include path, so a dependency
# that is not written here does not compile. A folder comes after the ones inside
# it: make 3.81, the Mac's, takes the first rule that matches. The dot is shalimar
# itself, which holds the intermediate representation.
MODULES := common frontend/lexer frontend/ast interface frontend/sema frontend . irgen backend driver

USES_common         :=
USES_frontend/lexer := common
USES_frontend/ast   :=
USES_interface      := common frontend/ast
USES_frontend/sema  := common frontend/ast interface
USES_frontend       := common frontend/lexer frontend/ast
USES_.              := common
USES_irgen          := common . frontend/ast frontend/sema interface
USES_backend        := common .
USES_driver         := common frontend/lexer frontend/ast frontend/sema frontend interface . irgen backend

SOURCES := $(foreach module,$(MODULES),$(wildcard shalimar/$(module)/*.cpp))
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(SOURCES))
HEADERS := $(foreach module,$(MODULES),$(wildcard shalimar/$(module)/*.h)) shalimar/frontend/sema/Library.inc

define MODULE_RULE
$(BUILD)/shalimar/$(1)/%.o: shalimar/$(1)/%.cpp $(HEADERS)
	@mkdir -p $$(dir $$@)
	$(CXX) $(CXXFLAGS) -Ishalimar/$(1) $(foreach used,$(USES_$(1)),-Ishalimar/$(used)) -c $$< -o $$@
endef
$(foreach module,$(MODULES),$(eval $(call MODULE_RULE,$(module))))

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
	sed -e 's/Builtin::Shape::/Builtin::/g' -e 's/nullptr/0/g' -e '1,4d' $(SIX)/src/Library.inc > shalimar/frontend/sema/Library.inc

clean:
	rm -rf $(BUILD) lib shalimar.exe

.PHONY: all test library clean
