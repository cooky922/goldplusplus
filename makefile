ifneq ($(wildcard .env),)
    include .env
    export NONSTDLIB_DIR GOLDLIB_DIR
endif

# Fallbacks if .env is missing or variables aren't set
NONSTDLIB_DIR ?= ../nonstdlib
GOLDLIB_DIR   ?= .

# Normalize Windows backslashes in paths for consistent -I and Make rules
NONSTDLIB_DIR := $(subst \,/,$(NONSTDLIB_DIR))
GOLDLIB_DIR   := $(subst \,/,$(GOLDLIB_DIR))

# Variables
CXX_COMPILER := g++
CXX_LINKER   := ar
CXX_VERSION  := -std=gnu++29
# This MinGW snapshot supports terminating contracts without linking a handler in quick_enforce mode.
CXX_CONTRACT_FLAGS := -fcontracts -fcontract-evaluation-semantic=quick_enforce
CXX_COMPILE_FLAGS := $(CXX_CONTRACT_FLAGS) -ffold-simple-inlines \
                     -fconstexpr-fp-except \
                     -pedantic -Wall -m64
DEFINES      :=
INCLUDE_DIR  := -I$(NONSTDLIB_DIR)/include \
                -I$(GOLDLIB_DIR)/include

CXX_COMPILE_COMMON := $(CXX_COMPILER) $(CXX_COMPILE_FLAGS) $(CXX_VERSION) $(DEFINES) $(INCLUDE_DIR)

SRC := $(wildcard src/*.cpp)
OBJ := $(patsubst src/%.cpp,lib/%.o,$(SRC))
API_TEST_SRC := $(wildcard testsuites/*/*.cpp)
API_TESTS := $(API_TEST_SRC:.cpp=.test)

# Default Target: build and clean
all: rebuild clean

# Build core archive from object files
lib/libgold++_core.a: $(OBJ)
	$(CXX_LINKER) rcs $@ $(OBJ)

# Merge archive
lib/libgold++.a: lib/libgold++_core.a
	$(file > lib/.merge.mri,CREATE lib/libgold++.a)
	$(file >> lib/.merge.mri,ADDLIB lib/libgold++_core.a)
	$(file >> lib/.merge.mri,ADDLIB lib/external_dep/libstdc++_libbacktrace.a)
	$(file >> lib/.merge.mri,ADDLIB lib/external_dep/libdl.a)
	$(file >> lib/.merge.mri,ADDLIB lib/external_dep/libdbghelp.a)
	$(file >> lib/.merge.mri,ADDLIB lib/external_dep/libimagehlp.a)
	$(file >> lib/.merge.mri,SAVE)
	$(file >> lib/.merge.mri,END)
	$(CXX_LINKER) -M < lib/.merge.mri
	strip --strip-unneeded $@

# General symbol list
lib/libgold++_sym.txt: lib/libgold++.a
	nm -C $< > $@

# Compile any src/*.cpp to lib/*.o
lib/%.o: src/%.cpp
	$(CXX_COMPILE_COMMON) -c $< -o $@

# Portable clean and reset (Bash/MSYS2/Git Bash vs cmd.exe/PowerShell)
ifdef SHLVL
clean:
	rm -f testsuite/*.o testsuite/*.exe lib/libgold++_core.a lib/*.o lib/st*
	rm -f -- '//./$(CURDIR)/nul' 2>/dev/null || true
reset:
	rm -f lib/libgold++.a lib/libgold++_sym.txt
else
clean:
	cmd /C del /Q /F testsuite\*.o testsuite\*.exe lib\libgold++_core.a lib\*.o lib\st* 2>NUL || exit /B 0
	cmd /C del /Q /F "\\?\$(subst /,\,$(CURDIR))\nul" 2>NUL || exit /B 0
reset:
	cmd /C del /Q /F lib\libgold++.a lib\libgold++_sym.txt 2>NUL || exit /B 0
endif

# Rebuild
rebuild: reset build clean

# Build
build: lib/libgold++.a lib/libgold++_sym.txt clean

# Discover and run standalone API tests.
test: $(API_TESTS) test-contracts

test-contracts: testsuites/numeric.contracts/violations.test
	$(eval contract_cases := $(shell "./testsuites/numeric.contracts/violations.exe" --list))
	$(if $(contract_cases),,$(error Contract violation cases are unavailable))
	$(foreach case,$(contract_cases),$(shell "./testsuites/numeric.contracts/violations.exe" $(case))$(if $(filter 42,$(.SHELLSTATUS)),,$(error Contract violation case $(case) failed with exit status $(.SHELLSTATUS))))
	@echo Contract violation cases passed

$(API_TESTS): %.test: %.cpp
	$(CXX_COMPILE_COMMON) -fno-exceptions -Wextra -O2 "$<" -o "$*.exe"
	"./$*.exe"

.PHONY: all build rebuild reset clean test test-contracts $(API_TESTS)