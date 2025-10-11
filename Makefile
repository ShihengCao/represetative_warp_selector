# Compiler
CXX = g++

# C++ Standard
CXXFLAGS = -std=c++17 -Wall -Wextra -g # -g for debugging info, -Wall -Wextra for warnings

# Directories
# GCOM_REPOS_ROOT = ~/analytical_model_repos/gcom
GZSTREAM_DIR = /staff/caoshiheng/analytical_model_repos/gcom/third-party/gzstream

# GCSTACK_REPOS_ROOT = /staff/caoshiheng/analytical_model_repos/gcstack_gcscaler/gcscaler
BOOST_ROOT = /staff/caoshiheng/local/boost_1_86_0
BOOST_LIB_DIR = $(BOOST_ROOT)/stage/lib

# Include Paths (-I)
INCLUDE_PATHS = \
	-I$(GZSTREAM_DIR) \
	-I$(BOOST_ROOT) \
	-I. # Include current directory for trace_parser.h

# Library Paths (-L)
LIBRARY_PATHS = -L$(BOOST_LIB_DIR)

# Libraries to link (-l)
LIBRARIES = -lz -lboost_serialization -lstdc++fs

# Source files
TRACE_PARSER_SRCS = trace_parser.cc $(GZSTREAM_DIR)/gzstream.C
TXT_CONVERTER_SRCS = txt_to_boost_bin.cc

# Executable names
TRACE_PROCESSOR_TARGET = trace_processor.out
TXT_CONVERTER_TARGET = txt_to_boost_bin.out

.PHONY: all clean

all: $(TRACE_PROCESSOR_TARGET) $(TXT_CONVERTER_TARGET)

$(TRACE_PROCESSOR_TARGET): $(TRACE_PARSER_SRCS)
	$(CXX) $(CXXFLAGS) $(TRACE_PARSER_SRCS) $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(LIBRARIES) -o $@

$(TXT_CONVERTER_TARGET): $(TXT_CONVERTER_SRCS)
	$(CXX) $(CXXFLAGS) $(TXT_CONVERTER_SRCS) $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(LIBRARIES) -o $@

clean:
	rm -f $(TRACE_PROCESSOR_TARGET) $(TXT_CONVERTER_TARGET)