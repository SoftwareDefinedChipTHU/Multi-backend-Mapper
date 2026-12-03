# Standalone SAT mapper. Build with Cygwin GCC/make, or GNU make on Linux.
# CaDiCaL sources are bundled; there is no Gurobi or MCTS dependency.
.DEFAULT_GOAL := all
CXX ?= g++
CC ?= gcc
STRIP ?= strip
CADICAL_DIR ?= CaDiCaL
OUTDIR ?= build/sat
CADICAL_LIB := $(CADICAL_DIR)/build/libcadical.a
CADICAL_SOURCES := $(wildcard $(CADICAL_DIR)/src/*.cpp $(CADICAL_DIR)/src/*.hpp $(CADICAL_DIR)/src/*.h $(CADICAL_DIR)/src/*.c $(CADICAL_DIR)/contrib/*.cpp)
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -Wpedantic
CPPFLAGS += -I. -I$(CADICAL_DIR)/src
DEPFLAGS := -MMD -MP
# Keep the Windows runtime requirement to cygwin1.dll alone.
ifeq ($(shell uname -o),Cygwin)
LDFLAGS += -static-libstdc++ -static-libgcc
endif
TARGET := $(OUTDIR)/satmapper.exe
MIN_TARGET := $(OUTDIR)/satmapper_minrouting.exe
TEST_TARGET := $(OUTDIR)/sat_mapper_regression.exe
ROUTER_TEST_TARGET := $(OUTDIR)/sat_router_regression.exe
MIN_TEST_TARGET := $(OUTDIR)/sat_minrouting_regression.exe

.PHONY: all minrouting test test-router test-minrouting test-cli test-all clean install-bin
all: $(TARGET)
minrouting: $(MIN_TARGET)

$(CADICAL_DIR)/build/makefile: $(CADICAL_DIR)/configure $(CADICAL_DIR)/makefile.in
	cd "$(CADICAL_DIR)" && CXX="$(CXX)" CC="$(CC)" sh ./configure

$(CADICAL_LIB): $(CADICAL_DIR)/build/makefile $(CADICAL_SOURCES)
	+$(MAKE) -C "$(CADICAL_DIR)/build" libcadical.a

$(OUTDIR):
	mkdir -p "$@"

$(OUTDIR)/SATMapper.o: SATMapper.cpp SATMapper.h SATModel.h $(CADICAL_DIR)/src/cadical.hpp | $(OUTDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(OUTDIR)/%.o: %.cpp | $(OUTDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(TARGET): $(OUTDIR)/SATMapper.o $(OUTDIR)/RunSATMapper.o $(CADICAL_LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(MIN_TARGET): $(OUTDIR)/SATMapper.o $(OUTDIR)/SATMapperMinRouting.o $(OUTDIR)/RunSATMapperMinRouting.o $(CADICAL_LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUTDIR)/sat_mapper_regression.o: tests/sat_mapper_regression.cpp SATMapper.h | $(OUTDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(TEST_TARGET): $(OUTDIR)/SATMapper.o $(OUTDIR)/sat_mapper_regression.o $(CADICAL_LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUTDIR)/sat_router_regression.o: tests/sat_router_regression.cpp SATMapper.h SATModel.h | $(OUTDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(ROUTER_TEST_TARGET): $(OUTDIR)/SATMapper.o $(OUTDIR)/sat_router_regression.o $(CADICAL_LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OUTDIR)/sat_minrouting_regression.o: tests/sat_minrouting_regression.cpp SATMapperMinRouting.h | $(OUTDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(MIN_TEST_TARGET): $(OUTDIR)/SATMapper.o $(OUTDIR)/SATMapperMinRouting.o $(OUTDIR)/sat_minrouting_regression.o $(CADICAL_LIB)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

test: $(TEST_TARGET)
	./$(TEST_TARGET)
test-router: $(ROUTER_TEST_TARGET)
	./$(ROUTER_TEST_TARGET)
test-minrouting: $(MIN_TEST_TARGET)
	./$(MIN_TEST_TARGET)
test-cli: $(TARGET) $(MIN_TARGET)
	python3 tests/sat_cli_smoke.py --mapper "$(TARGET)" --minrouting "$(MIN_TARGET)"
test-all: test test-router test-minrouting test-cli

# Export ready-to-run executables; source distribution omits build products.
install-bin: $(TARGET) $(MIN_TARGET)
	mkdir -p bin
	cp $(TARGET) $(MIN_TARGET) bin/
	$(STRIP) --strip-unneeded bin/satmapper.exe bin/satmapper_minrouting.exe

# Delete only mapper-generated files, leaving CaDiCaL and user maps intact.
clean:
	rm -f $(OUTDIR)/*.o $(OUTDIR)/*.d $(TARGET) $(MIN_TARGET) $(TEST_TARGET) $(ROUTER_TEST_TARGET) $(MIN_TEST_TARGET)

-include $(wildcard $(OUTDIR)/*.d)
