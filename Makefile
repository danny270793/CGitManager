# Variables work like constants: $(NAME) is replaced by the value on the right of "=".
# "?=" sets a value only if none was given, e.g. "make VERSION=1.2.3" replaces it.

# The version of the program. This is the only place where it is written.
VERSION ?= 0.1.0

# The compiler program to run. "clang" is installed with Xcode command line tools.
CC = clang

# Flags passed to the compiler:
#   -Wall    turn on the common warnings
#   -Wextra  turn on some extra warnings
#   -Werror  treat every warning as an error, so the build stops until it is fixed
#   -g       add debug info so a debugger can show line numbers
CFLAGS = -Wall -Wextra -Werror -g

# -DVERSION="x" works like writing #define VERSION "x" in the code.
DEFINES = -DVERSION='"$(VERSION)"'

# Extra checks used by the tests: they stop the program on memory mistakes.
SANITIZERS = -fsanitize=address,undefined -fno-sanitize-recover=all

# Where the compiled programs are written.
TARGET = build/gitmanager
TEST_TARGET = build/tests

# "make install" copies the program to $(PREFIX)/bin with this name.
PREFIX ?= /usr/local
INSTALL_NAME = git-manager

# wildcard finds the files by itself, so new files do not need to be added here.
SOURCES = $(wildcard src/*.c)
HEADERS = $(wildcard src/*.h)

# The tests have their own main(), so they use every source except src/main.c.
TEST_SOURCES = $(wildcard tests/*.c) $(filter-out src/main.c,$(SOURCES))

# "all" is the default target: running plain "make" runs the first target in the file.
all: $(TARGET)

# Each src/name.c is compiled to build/name.o. "%" matches the name in both patterns.
# Headers are listed as inputs of every object, so changing one rebuilds them all.
OBJECTS = $(patsubst src/%.c,build/%.o,$(SOURCES))

# Make cannot see a VERSION typed on the command line, so it is saved in a file.
# FORCE makes the check run every time, but the file is only rewritten when VERSION changed.
build/version.txt: FORCE
	mkdir -p build
	echo '$(VERSION)' | cmp -s - $@ || echo '$(VERSION)' > $@

FORCE:

build/%.o: src/%.c $(HEADERS) build/version.txt Makefile
	mkdir -p build
	$(CC) $(CFLAGS) $(DEFINES) -c $< -o $@

# A target is "output: inputs". Make runs the recipe (the indented lines) only when an
# input is newer than the output, or the output does not exist. The Makefile is an
# input too, so changing VERSION rebuilds. Recipe lines must start with a TAB.
# Linking only joins the object files, so it is fast.
$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS) Makefile
	mkdir -p build
	$(CC) $(CFLAGS) $(SANITIZERS) -Isrc $(TEST_SOURCES) -o $(TEST_TARGET)

# Builds, then runs the program: make run ARGS="lookup /path"
run: $(TARGET)
	./$(TARGET) $(ARGS)

# Builds the program with the memory checks on: run it like build/gitmanager.
# Mistakes such as reading past an array or using freed memory stop it with a report.
asan:
	mkdir -p build
	$(CC) $(CFLAGS) $(SANITIZERS) $(DEFINES) $(SOURCES) -o build/gitmanager-asan

# Runs the C tests and then the command line tests.
test: $(TEST_TARGET) $(TARGET)
	./$(TEST_TARGET)
	sh tests/cli.sh $(TARGET) $(VERSION)

# DESTDIR is empty normally; packaging tools use it to install into another folder.
install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/$(INSTALL_NAME)

# "@" hides the command itself, so only the text is printed.
help:
	@echo "make                  build $(TARGET)"
	@echo "make run ARGS=...     build and run, e.g. ARGS=\"lookup .\""
	@echo "make asan             build build/gitmanager-asan with memory checks on"
	@echo "make test             run the tests"
	@echo "make install          copy to $(PREFIX)/bin/$(INSTALL_NAME) (may need sudo)"
	@echo "make format           format the C sources with clang-format"
	@echo "make clean            delete the build folder"
	@echo "make help             show this message"

# Rewrites the C sources in place with the style in .clang-format.
format:
	clang-format -i $(SOURCES) $(HEADERS) $(wildcard tests/*.c)

# Deletes everything the build created.
clean:
	rm -rf build

# These names are commands, not files.
.PHONY: all run asan test install format help clean
