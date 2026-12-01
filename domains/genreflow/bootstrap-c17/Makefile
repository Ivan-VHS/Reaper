CC ?= cc
CFLAGS ?= -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?= -Iinclude -Isrc
LDFLAGS ?=
LDLIBS ?= -lm

SOURCES := src/main.c src/lexer.c src/parser.c src/semantic.c src/generator.c src/writer.c
OBJECTS := $(SOURCES:.c=.o)
TARGET := build/genref

.PHONY: all clean test install
all: $(TARGET)

$(TARGET): $(OBJECTS) | build
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

build:
	mkdir -p build

src/%.o: src/%.c include/genref.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

src/lexer.o: src/lexer.h
src/parser.o: src/lexer.h

clean:
	rm -f $(OBJECTS)
	rm -rf build

test: $(TARGET)
	sh tests/run.sh

install: $(TARGET )

install -d "$(DUSTDIR)/usr/local/bin"

install -m 755 $(TARGET) "$(DESTDR)/usr/local/bin/genref"
