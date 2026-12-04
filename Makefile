.DEFAULT_GOAL := all

FLEX ?= flex
BISON ?= bison
CC = gcc
CXX = g++

BUILD_DIR ?= build
CFLAGS ?= -Wall -Wextra
CXXFLAGS ?= -Wall -Wextra
LDLIBS ?= -lm

LEX_SOURCES := $(shell find . -type f \( -iname '*.l' -o -iname '*.lex' \) -not -path './.git/*' -not -path './$(BUILD_DIR)/*' | sort)
YACC_SOURCES := $(shell find . -type f \( -iname '*.y' -o -iname '*.yacc' \) -not -path './.git/*' -not -path './$(BUILD_DIR)/*' | sort)
C_SOURCES := $(shell find . -type f -iname '*.c' -not -path './.git/*' -not -path './$(BUILD_DIR)/*' ! -name 'lex.yy.c' ! -name 'y.tab.c' ! -name 'parser.tab.c' | sort)
CPP_SOURCES := $(shell find . -type f \( -iname '*.cc' -o -iname '*.cpp' -o -iname '*.cxx' \) -not -path './.git/*' -not -path './$(BUILD_DIR)/*' | sort)
INCLUDE_DIRS := $(shell find . -type d -not -path './.git*' -not -path './$(BUILD_DIR)*' | sort)
INCLUDE_FLAGS := -I. -I$(BUILD_DIR) $(addprefix -I,$(INCLUDE_DIRS))

C_OBJECTS := $(patsubst ./%.c,$(BUILD_DIR)/obj/%.o,$(C_SOURCES))
CC_OBJECTS := $(patsubst ./%.cc,$(BUILD_DIR)/obj/%.o,$(filter %.cc,$(CPP_SOURCES)))
CPP_OBJECTS := $(patsubst ./%.cpp,$(BUILD_DIR)/obj/%.o,$(filter %.cpp,$(CPP_SOURCES)))
CXX_OBJECTS := $(patsubst ./%.cxx,$(BUILD_DIR)/obj/%.o,$(filter %.cxx,$(CPP_SOURCES)))
SUPPORT_OBJECTS := $(C_OBJECTS) $(CC_OBJECTS) $(CPP_OBJECTS) $(CXX_OBJECTS)

ifneq ($(filter Windows_NT MINGW% MSYS%,$(OS) $(shell uname -s)),)
TARGET ?= $(BUILD_DIR)/shop-bill-compiler.exe
else
TARGET ?= $(BUILD_DIR)/shop-bill-compiler
endif

.PHONY: all build test clean

all: build

ifeq ($(words $(LEX_SOURCES)),1)
ifeq ($(words $(YACC_SOURCES)),1)
LEX_SOURCE := $(firstword $(LEX_SOURCES))
YACC_SOURCE := $(firstword $(YACC_SOURCES))
PARSER_OBJECT := $(BUILD_DIR)/obj/y.tab.o
LEXER_OBJECT := $(BUILD_DIR)/obj/lex.yy.o

build: $(TARGET)

$(TARGET): $(PARSER_OBJECT) $(LEXER_OBJECT) $(SUPPORT_OBJECTS) | $(BUILD_DIR)
	$(if $(strip $(SUPPORT_OBJECTS)),$(CXX),$(CC)) $(LDFLAGS) -o "$@" $^ $(LDLIBS)

$(BUILD_DIR)/y.tab.c: $(YACC_SOURCE) | $(BUILD_DIR)
	$(BISON) -Wall -d -o "$@" "$<"

$(BUILD_DIR)/y.tab.h: $(BUILD_DIR)/y.tab.c
	@test -f "$@" || { echo "Bison did not generate $@" >&2; exit 1; }

$(BUILD_DIR)/lex.yy.c: $(LEX_SOURCE) | $(BUILD_DIR)
	$(FLEX) --noyywrap -o "$@" "$<"

$(PARSER_OBJECT): $(BUILD_DIR)/y.tab.c $(BUILD_DIR)/y.tab.h
	@mkdir -p "$(dir $@)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDE_FLAGS) -c "$<" -o "$@"

$(LEXER_OBJECT): $(BUILD_DIR)/lex.yy.c $(BUILD_DIR)/y.tab.h
	@mkdir -p "$(dir $@)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDE_FLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/obj/%.o: ./%.c
	@mkdir -p "$(dir $@)"
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INCLUDE_FLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/obj/%.o: ./%.cc
	@mkdir -p "$(dir $@)"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDE_FLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/obj/%.o: ./%.cpp
	@mkdir -p "$(dir $@)"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDE_FLAGS) -c "$<" -o "$@"

$(BUILD_DIR)/obj/%.o: ./%.cxx
	@mkdir -p "$(dir $@)"
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(INCLUDE_FLAGS) -c "$<" -o "$@"

else
build:
	@echo "Expected exactly one .y or .yacc grammar; found $(words $(YACC_SOURCES))." >&2
	@exit 1
endif
else
build:
	@echo "Expected exactly one .l or .lex lexer; found $(words $(LEX_SOURCES))." >&2
	@exit 1
endif

$(BUILD_DIR):
	mkdir -p "$@"

test: build
	@test -f tests/run.sh || { echo "Missing tests/run.sh" >&2; exit 1; }
	bash tests/run.sh "$(TARGET)"

clean:
	$(RM) -r "$(BUILD_DIR)"
