# Variables work like constants: $(NAME) is replaced by the value on the right of "=".

# The compiler program to run. "clang" is installed with Xcode command line tools.
CC = clang

# Flags passed to the compiler:
#   -Wall    turn on the common warnings
#   -Wextra  turn on some extra warnings
#   -g       add debug info so a debugger can show line numbers
CFLAGS = -Wall -Wextra -g

# Where the compiled program is written. build/ is created by the mkdir command below.
TARGET = build/gitmanager

# The .c files to compile and the .h files they include.
SOURCES = src/main.c src/git.c src/terminal.c src/directory.c src/table.c
HEADERS = src/git.h src/terminal.h src/directory.h src/table.h

# "all" is the default target: running plain "make" runs the first target in the file.
# Its only job is to require $(TARGET), so making "all" builds the program.
all: $(TARGET)

# A target is "output: inputs". Make rebuilds the recipe (the indented lines below) only
# when a source or header is newer than the executable, or the executable does not exist yet.
# Each recipe line must start with a TAB character, not spaces.
# Recipe lines are printed before they run, so comments go here and not inside the recipe.
# Recipe, in order:
#   mkdir -p build   creates the build/ folder; -p means no error if it already exists.
#   $(CC) ...        compiles SOURCES into TARGET. It expands to:
#                    clang -Wall -Wextra -g src/main.c src/git.c src/terminal.c src/directory.c src/table.c -o build/gitmanager
$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

# "run" builds the program first (because it depends on $(TARGET)), then executes it.
# "./" is needed because build/gitmanager is not in a folder listed in PATH.
run: $(TARGET)
	./$(TARGET) $(ARGS)

# "clean" deletes everything the build created. rm -rf removes the folder and its contents
# without asking for confirmation.
clean:
	rm -rf build

# Tells make these names are commands, not files. Without this, a file named "clean"
# in the folder would stop "make clean" from running.
.PHONY: all run clean
