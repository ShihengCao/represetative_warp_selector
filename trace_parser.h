// developed by Mahmoud Khairy, Purdue Univ
// abdallm@purdue.edu

#ifndef TRACE_PARSER_H
#define TRACE_PARSER_H

#include <bitset>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "gzstream.h" // Assuming this is available for reading .gz files
#include <boost/archive/binary_oarchive.hpp>
#include <boost/serialization/vector.hpp>

// Define WARP_SIZE, MAX_DST, MAX_SRC, and address_format enum if not already defined
#ifndef WARP_SIZE
#define WARP_SIZE 32
#endif

#ifndef MAX_DST
#define MAX_DST 8
#endif

#ifndef MAX_SRC
#define MAX_SRC 8
#endif

enum address_format { list_all = 0, base_stride, base_delta };

// Instruction Type Classification (New Enum)
enum class InstructionType {
    INT,
    FP,
    FP16,
    DP,
    SFU,
    TENSOR,
    MEM_LOAD,
    MEM_STORE,
    BRANCH,
    CALL,
    RET,
    SPECIALIZED_UNIT_1,
    SPECIALIZED_UNIT_2,
    SPECIALIZED_UNIT_3,
    SPECIALIZED_UNIT_4,
    SPECIALIZED_UNIT_5,
    SPECIALIZED_UNIT_6,
    SPECIALIZED_UNIT_7,
    SPECIALIZED_UNIT_8,
    UNKNOWN // Default for unclassified instructions
};

struct inst_memadd_info_t {
    unsigned long long addrs[WARP_SIZE];
    unsigned width;

    void base_stride_decompress(unsigned long long base_address, int stride,
                                const std::bitset<WARP_SIZE> &mask);
    void base_delta_decompress(unsigned long long base_address,
                               const std::vector<long long> &deltas,
                               const std::bitset<WARP_SIZE> &mask);
};

class inst_trace_t {
public:
    inst_trace_t();
    ~inst_trace_t();
    inst_trace_t(const inst_trace_t &b);

    bool parse_from_string(std::string trace, unsigned trace_version);
    bool check_opcode_contain(const std::vector<std::string> &opcode,
                              std::string param) const;
    std::vector<std::string> get_opcode_tokens() const;
    unsigned get_datawidth_from_opcode(
        const std::vector<std::string> &opcode) const;

    // New function for instruction classification
    InstructionType classify_instruction_type() const;


    unsigned long long m_pc;
    unsigned long long mask;
    unsigned reg_dsts_num;
    int reg_dest[MAX_DST];
    std::string opcode;
    unsigned reg_srcs_num;
    int reg_src[MAX_SRC];
    inst_memadd_info_t *memadd_info;
};

struct kernel_trace_t {
    kernel_trace_t();
    std::string kernel_name;
    int kernel_id;
    int grid_dim_x, grid_dim_y, grid_dim_z;
    int tb_dim_x, tb_dim_y, tb_dim_z;
    int shmem;
    int nregs;
    unsigned long cuda_stream_id;
    int binary_verion;
    std::string nvbit_verion;
    int trace_verion;
    unsigned long long shmem_base_addr;
    unsigned long long local_base_addr;
    igzstream *ifs; // Input stream for the trace file
};

enum class command_type { cpu_gpu_mem_copy, kernel_launch };

struct trace_command {
    command_type m_type;
    std::string command_string;
};

class trace_parser {
public:
    trace_parser(const char *kernellist_filepath);
    std::vector<trace_command> parse_commandlist_file();
    void parse_memcpy_info(const std::string &memcpy_command, size_t &address,
                           size_t &count);
    kernel_trace_t *parse_kernel_info(const std::string &kerneltraces_filepath);
    void kernel_finalizer(kernel_trace_t *trace_info);
    void get_next_threadblock_traces(
        std::vector<std::vector<inst_trace_t> *> threadblock_traces,
        unsigned trace_version, igzstream *ifs);

private:
    std::string kernellist_filename;
};

// Data structure shared with external warp selector
struct KernelRepWarp {
    int kernelNumber;
    int repWarpIdx;

    template <class Archive>
    void serialize(Archive &ar, const unsigned int version) {
        ar &kernelNumber;
        ar &repWarpIdx;
    }
};

#endif // TRACE_PARSER_H