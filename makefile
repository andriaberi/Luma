# Luma compiler (stage 0, written in C++)
#
#   make          build build/luma
#   make clean    delete build/
#   make test     run tests: make test [update] [folder | folder/test ...]
#   make help     list targets

CXX      ?= c++
CXXFLAGS ?= -O0 -g3
WARN     := -Wall -Wextra -Wpedantic -Wshadow -Wmissing-declarations
CPPFLAGS += -Isrc

BIN := build/luma
SRC := $(shell find src -name '*.cpp')
OBJ := $(SRC:src/%.cpp=build/%.o)

all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

# -MMD -MP: track header dependencies so editing a .h rebuilds what uses it.
build/%.o: src/%.cpp makefile
	@mkdir -p $(@D)
	$(CXX) -std=c++20 $(WARN) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c -o $@ $<

# Words after "test" (update, cli, lex/basic) go to the test runner, not to make.
ifeq (test,$(firstword $(MAKECMDGOALS)))
TEST_ARGS := $(wordlist 2,$(words $(MAKECMDGOALS)),$(MAKECMDGOALS))
$(eval $(TEST_ARGS):;@:)
.PHONY: $(TEST_ARGS)
endif

test: $(BIN)
	@tests/run.sh $(TEST_ARGS)

clean:
	rm -rf build

help:
	@sed -n 's/^#   //p' makefile

-include $(OBJ:.o=.d)

.PHONY: all clean help test
