# --- Detect Platform ---
ifeq ($(OS),Windows_NT)
    BIN_NAME = ecc_audit.exe
    CC = gcc
    MKDIR = if not exist build mkdir build
    RM_DIR = rmdir /s /q build
    RM_FILE = del /Q
    NULL_DEV = nul
    EXEC = build\$(BIN_NAME)
    INSTALL_DIR = $(USERPROFILE)\bin
    INSTALL_CMD = if not exist $(INSTALL_DIR) mkdir $(INSTALL_DIR) && copy build\$(BIN_NAME) $(INSTALL_DIR)
    PKG_NAME = ecc_audit_windows.zip
    PKG_CMD = powershell.exe -Command "Compress-Archive -Path build\$(BIN_NAME), README.md, LICENSE -DestinationPath $(PKG_NAME) -Force"
    STRIP = strip
else ifeq ($(shell uname),Darwin)
    BIN_NAME = ecc_audit
    CC = gcc
    MKDIR = mkdir -p build
    RM_DIR = rm -rf build
    RM_FILE = rm -f
    NULL_DEV = /dev/null
    EXEC = ./build/$(BIN_NAME)
    INSTALL_DIR = /usr/local/bin
    INSTALL_CMD = sudo cp build/$(BIN_NAME) $(INSTALL_DIR)
    PKG_NAME = ecc_audit_macos.tar.gz
    PKG_CMD = cp README.md LICENSE build/ && tar -czf $(PKG_NAME) -C build $(BIN_NAME) README.md LICENSE
    STRIP = strip
else
    BIN_NAME = ecc_audit
    CC = gcc
    MKDIR = mkdir -p build
    RM_DIR = rm -rf build
    RM_FILE = rm -f
    NULL_DEV = /dev/null
    EXEC = ./build/$(BIN_NAME)
    INSTALL_DIR = /usr/local/bin
    INSTALL_CMD = sudo cp build/$(BIN_NAME) $(INSTALL_DIR)
    PKG_NAME = ecc_audit_linux.tar.gz
    PKG_CMD = cp README.md LICENSE build/ && tar -czf $(PKG_NAME) -C build $(BIN_NAME) README.md LICENSE
    STRIP = strip
endif

# --- Configuration ---
CFLAGS = -O3 -Wall -static
SRC = main.c
OBJ_DIR = build
TARGET = $(OBJ_DIR)/$(BIN_NAME)

# --- Build Rules ---

all: $(TARGET)

$(TARGET): $(SRC)
	@$(MKDIR)
	@echo "Building $(BIN_NAME) in build directory..."
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)
	@# Ensure no binary exists in root directory
	@$(RM_FILE) $(BIN_NAME) 2>$(NULL_DEV) || (exit 0)
	@$(RM_FILE) ecc-audit 2>$(NULL_DEV) || (exit 0)
	@echo "-----------------------------------------------"
	@echo "Build complete: $(TARGET)"
	@echo "-----------------------------------------------"

release: all
	@$(STRIP) $(TARGET)
	@echo "Binary stripped for release."

package: release
	@echo "Packaging $(PKG_NAME)..."
	@$(PKG_CMD)
	@echo "Package ready: $(PKG_NAME)"

run: all
	$(EXEC)

install: release
	@echo "Installing to $(INSTALL_DIR)..."
	@$(INSTALL_CMD)
	@echo "Installation complete."

uninstall:
ifeq ($(OS),Windows_NT)
	@if exist $(INSTALL_DIR)\$(BIN_NAME) $(RM_FILE) $(INSTALL_DIR)\$(BIN_NAME)
else
	@sudo rm -f $(INSTALL_DIR)/$(BIN_NAME)
endif
	@echo "Binary removed."

clean:
	@$(RM_DIR) 2>$(NULL_DEV) || (exit 0)
	@$(RM_FILE) *.zip 2>$(NULL_DEV) || (exit 0)
	@$(RM_FILE) *.tar.gz 2>$(NULL_DEV) || (exit 0)
	@# Remove any stray binaries in root directory
	@$(RM_FILE) $(BIN_NAME) 2>$(NULL_DEV) || (exit 0)
	@$(RM_FILE) ecc-audit 2>$(NULL_DEV) || (exit 0)
	@$(RM_FILE) ecc_audit 2>$(NULL_DEV) || (exit 0)
	@echo "Cleaned build artifacts and archives."

.PHONY: all clean run release package install uninstall
