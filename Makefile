# Makefile for Gitlet

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -I./include
LDFLAGS =

# Directories
SRC_DIR = src
INCLUDE_DIR = include
OBJ_DIR = obj
BIN_DIR = bin

# Target executable
TARGET = $(BIN_DIR)/gitlet

# Source files
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/utils.c \
       $(SRC_DIR)/blob.c \
       $(SRC_DIR)/commit.c \
       $(SRC_DIR)/repo.c \
       $(SRC_DIR)/commands.c \
       $(SRC_DIR)/checkout.c

# Object files
OBJS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))

# Default target
all: directories $(TARGET)

# Create necessary directories
directories:
	@if not exist "$(OBJ_DIR)" mkdir "$(OBJ_DIR)"
	@if not exist "$(BIN_DIR)" mkdir "$(BIN_DIR)"

# Link object files to create executable
$(TARGET): $(OBJS)
	@echo "Linking $@..."
	$(CC) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"

# Compile source files to object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	@echo Cleaning build artifacts...
	@if exist "$(OBJ_DIR)" rmdir /s /q "$(OBJ_DIR)"
	@if exist "$(BIN_DIR)" rmdir /s /q "$(BIN_DIR)"
	@echo Clean complete

# Clean everything including .gitlet directory
distclean: clean
	@echo Removing .gitlet directory...
	@if exist ".gitlet" rmdir /s /q ".gitlet"
	@echo Distclean complete

# Run tests
test: $(TARGET)
	@echo Running tests...
	@cd tests && run_tests.bat

# Install (copy to system path)
install: $(TARGET)
	@echo "Installing gitlet to /usr/local/bin..."
	@cp $(TARGET) /usr/local/bin/gitlet
	@echo "Install complete"

# Uninstall
uninstall:
	@echo "Uninstalling gitlet from /usr/local/bin..."
	@rm -f /usr/local/bin/gitlet
	@echo "Uninstall complete"

# Help target
help:
	@echo "Gitlet Makefile"
	@echo ""
	@echo "Available targets:"
	@echo "  all         - Build the project (default)"
	@echo "  clean       - Remove build artifacts"
	@echo "  distclean   - Remove build artifacts and .gitlet directory"
	@echo "  test        - Run tests"
	@echo "  install     - Install gitlet to /usr/local/bin"
	@echo "  uninstall   - Remove gitlet from /usr/local/bin"
	@echo "  help        - Show this help message"

.PHONY: all directories clean distclean test install uninstall help