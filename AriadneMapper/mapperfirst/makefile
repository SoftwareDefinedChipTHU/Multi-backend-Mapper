# Unified MinGW build. Default: original MCTS; backend: runtime --ilp switch.
.DEFAULT_GOAL := all
CXX ?= g++
PYTHON ?= python
GUROBI_HOME ?= D:/Gurobi/win64
override GUROBI_HOME := $(subst \,/,$(GUROBI_HOME))
GUROBI_VERSION ?= 100

MCTS_OUTDIR ?= x64/Release
BACKEND_OUTDIR ?= x64/Backend
MCTS_OBJDIR := $(MCTS_OUTDIR)/obj
BACKEND_OBJDIR := $(BACKEND_OUTDIR)/obj
GUROBI_OBJDIR ?= x64/obj/gurobi
MCTS_TARGET := $(MCTS_OUTDIR)/mapRelease.exe
BACKEND_TARGET := $(BACKEND_OUTDIR)/mapBackend.exe
REGRESSION_TARGET := $(BACKEND_OUTDIR)/ilp_router_regression.exe

CXXFLAGS ?= -O2 -DNDEBUG -std=c++17 -pthread
CPPFLAGS += -include climits -I. -I"$(GUROBI_HOME)/include"
LDFLAGS ?= -pthread
LDFLAGS += -L"$(GUROBI_HOME)/lib" -L"$(GUROBI_HOME)/bin"
DEPFLAGS := -MMD -MP

COMMON_SOURCES := CNF.cpp cluster_mapping_validator.cpp dynamic_mapping_validator.cpp \
    Env.cpp montecarlo.cpp multithreading.cpp verifying.cpp
MCTS_SOURCES := $(COMMON_SOURCES) RunMapper.cpp
BACKEND_SOURCES := $(COMMON_SOURCES) MctsBackend.cpp RunBackend.cpp \
    ILPBackend.cpp ILPMappingIO.cpp ILPRouterMapper.cpp
MCTS_OBJECTS := $(MCTS_SOURCES:%.cpp=$(MCTS_OBJDIR)/%.o)
BACKEND_OBJECTS := $(BACKEND_SOURCES:%.cpp=$(BACKEND_OBJDIR)/%.o)
REGRESSION_OBJECT := $(BACKEND_OBJDIR)/ilp_router_regression.o

# Compile the official SDK wrapper to avoid mixing MSVC and MinGW C++ ABIs.
GUROBI_CPP_DIR := $(GUROBI_HOME)/src/cpp
GUROBI_CPP_SOURCES := $(wildcard $(GUROBI_CPP_DIR)/*.cpp)
GUROBI_OBJECTS := $(patsubst $(GUROBI_CPP_DIR)/%.cpp,$(GUROBI_OBJDIR)/%.o,$(GUROBI_CPP_SOURCES))
ifeq ($(GUROBI_CPP_SOURCES),)
GUROBI_LIBS := -lgurobi_c++md2017 -lgurobi$(GUROBI_VERSION)
else
GUROBI_LIBS := -lgurobi$(GUROBI_VERSION)
endif

.PHONY: all mcts backend ilp all-backends test clean
all: mcts
mcts: $(MCTS_TARGET)
backend: $(BACKEND_TARGET)
ilp: backend
all-backends: mcts backend

$(MCTS_OUTDIR) $(BACKEND_OUTDIR) $(MCTS_OBJDIR) $(BACKEND_OBJDIR) $(GUROBI_OBJDIR):
	mkdir -p "$@"

$(MCTS_OBJDIR)/%.o: %.cpp | $(MCTS_OBJDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c "$<" -o "$@"

# Only the combined backend's CNF translation unit enables legacy mesh ILP.
# Its macros must never propagate to MCTS entry/search translation units.
$(BACKEND_OBJDIR)/CNF.o: CPPFLAGS += -DILP -DARIADNE_LEGACY_ILP_RUNTIME
$(BACKEND_OBJDIR)/%.o: %.cpp | $(BACKEND_OBJDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c "$<" -o "$@"

$(GUROBI_OBJDIR)/%.o: $(GUROBI_CPP_DIR)/%.cpp | $(GUROBI_OBJDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -I"$(GUROBI_CPP_DIR)" -c "$<" -o "$@"

$(MCTS_TARGET): $(MCTS_OBJECTS) $(GUROBI_OBJECTS) | $(MCTS_OUTDIR)
	$(CXX) $(CXXFLAGS) $^ -o "$@" $(LDFLAGS) $(GUROBI_LIBS)

$(BACKEND_TARGET): $(BACKEND_OBJECTS) $(GUROBI_OBJECTS) | $(BACKEND_OUTDIR)
	$(CXX) $(CXXFLAGS) $^ -o "$@" $(LDFLAGS) $(GUROBI_LIBS)

$(REGRESSION_OBJECT): tests/ilp_router_regression.cpp | $(BACKEND_OBJDIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c "$<" -o "$@"

$(REGRESSION_TARGET): $(BACKEND_OBJDIR)/ILPMappingIO.o $(BACKEND_OBJDIR)/ILPRouterMapper.o $(REGRESSION_OBJECT) $(GUROBI_OBJECTS) | $(BACKEND_OUTDIR)
	$(CXX) $(CXXFLAGS) $^ -o "$@" $(LDFLAGS) $(GUROBI_LIBS)

test: $(MCTS_TARGET) $(BACKEND_TARGET) $(REGRESSION_TARGET)
	./$(REGRESSION_TARGET)
	$(PYTHON) tests/ilp_backend_smoke.py --mapper "$(BACKEND_TARGET)" --baseline "$(MCTS_TARGET)"

# Remove only known build products; leave unrelated files in output directories.
clean:
	rm -f $(MCTS_OBJECTS) $(BACKEND_OBJECTS) $(GUROBI_OBJECTS) $(REGRESSION_OBJECT) \
	    $(MCTS_OBJECTS:.o=.d) $(BACKEND_OBJECTS:.o=.d) $(GUROBI_OBJECTS:.o=.d) $(REGRESSION_OBJECT:.o=.d) \
	    "$(MCTS_TARGET)" "$(BACKEND_TARGET)" "$(REGRESSION_TARGET)"

-include $(MCTS_OBJECTS:.o=.d) $(BACKEND_OBJECTS:.o=.d) $(GUROBI_OBJECTS:.o=.d) $(REGRESSION_OBJECT:.o=.d)
