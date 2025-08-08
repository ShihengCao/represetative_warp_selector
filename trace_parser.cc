// developed by Mahmoud Khairy, Purdue Univ
// abdallm@purdue.edu

#include <bits/stdc++.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem> // For iterating through directories

#include "trace_parser.h"

// Forward declaration for helper functions (if not already in .h)
bool is_number(const std::string &s);
void split(const std::string &str, std::vector<std::string> &cont,
           char delimi);

bool is_number(const std::string &s) {
    std::string::const_iterator it = s.begin();
    while (it != s.end() && std::isdigit(*it)) ++it;
    return !s.empty() && it == s.end();
}

void split(const std::string &str, std::vector<std::string> &cont,
           char delimi) {
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimi)) {
        cont.push_back(token);
    }
}

inst_trace_t::inst_trace_t() { memadd_info = NULL; }

inst_trace_t::~inst_trace_t() {
    if (memadd_info != NULL) delete memadd_info;
}

inst_trace_t::inst_trace_t(const inst_trace_t &b) {
    m_pc = b.m_pc;
    mask = b.mask;
    reg_dsts_num = b.reg_dsts_num;
    for (unsigned i = 0; i < reg_dsts_num; ++i) reg_dest[i] = b.reg_dest[i];
    opcode = b.opcode;
    reg_srcs_num = b.reg_srcs_num;
    for (unsigned i = 0; i < reg_srcs_num; ++i) reg_src[i] = b.reg_src[i];

    // Deep copy for memadd_info
    if (b.memadd_info != NULL) {
        memadd_info = new inst_memadd_info_t();
        *memadd_info = *b.memadd_info; // Copy contents
    } else {
        memadd_info = NULL;
    }
}

bool inst_trace_t::check_opcode_contain(const std::vector<std::string> &opcode,
                                        std::string param) const {
    for (unsigned i = 0; i < opcode.size(); ++i)
        if (opcode[i] == param) return true;

    return false;
}

std::vector<std::string> inst_trace_t::get_opcode_tokens() const {
    std::istringstream iss(opcode);
    std::vector<std::string> opcode_tokens;
    std::string token;
    while (std::getline(iss, token, '.')) {
        if (!token.empty()) opcode_tokens.push_back(token);
    }
    return opcode_tokens;
}

unsigned inst_trace_t::get_datawidth_from_opcode(
    const std::vector<std::string> &opcode) const {
    for (unsigned i = 0; i < opcode.size(); ++i) {
        if (is_number(opcode[i])) {
            return (std::stoi(opcode[i], NULL) / 8);
        } else if (opcode[i][0] == 'U' && is_number(opcode[i].substr(1))) {
            // handle the U* case
            unsigned bits;
            sscanf(opcode[i].c_str(), "U%u", &bits);
            return bits / 8;
        }
    }

    return 4; // default is 4 bytes
}

// New function: Classify instruction type based on opcode
InstructionType inst_trace_t::classify_instruction_type() const {
    // This is a simplified classification based on common patterns.
    // A more robust solution might require a comprehensive opcode mapping
    // or external definition file.
    if (opcode.empty()) {
        return InstructionType::UNKNOWN;
    }

    // Convert opcode to uppercase for case-insensitive matching if needed
    std::string upper_opcode = opcode;
    std::transform(upper_opcode.begin(), upper_opcode.end(), upper_opcode.begin(), ::toupper);

    // Memory operations
    if (upper_opcode.rfind("LD", 0) == 0 || upper_opcode.rfind("LDC", 0) == 0 ||
        upper_opcode.rfind("LDS", 0) == 0 || upper_opcode.rfind("LDSLK", 0) == 0) {
        return InstructionType::MEM_LOAD;
    }
    if (upper_opcode.rfind("ST", 0) == 0 || upper_opcode.rfind("STG", 0) == 0 ||
        upper_opcode.rfind("STS", 0) == 0 || upper_opcode.rfind("STL", 0) == 0) {
        return InstructionType::MEM_STORE;
    }

    // Branch operations
    if (upper_opcode.rfind("BRA", 0) == 0 || upper_opcode.rfind("BRK", 0) == 0 ||
        upper_opcode.rfind("BSS", 0) == 0 || upper_opcode.rfind("BMOV", 0) == 0 ||
        upper_opcode.rfind("BMUL", 0) == 0 || upper_opcode.rfind("BSHFL", 0) == 0 ||
        upper_opcode.rfind("JMP", 0) == 0 || upper_opcode.rfind("SSY", 0) == 0) {
        return InstructionType::BRANCH;
    }

    // Call and Return operations
    if (upper_opcode.rfind("CALL", 0) == 0) {
        return InstructionType::CALL;
    }
    if (upper_opcode.rfind("RET", 0) == 0) {
        return InstructionType::RET;
    }

    // Floating-point (SP, FP16, DP)
    if (upper_opcode.find("FADD") != std::string::npos ||
        upper_opcode.find("FMUL") != std::string::npos ||
        upper_opcode.find("FFMA") != std::string::npos ||
        upper_opcode.find("FSUB") != std::string::npos ||
        upper_opcode.find("FDIV") != std::string::npos ||
        upper_opcode.find("FSQRT") != std::string::npos ||
        upper_opcode.find("FABS") != std::string::npos ||
        upper_opcode.find("FNEG") != std::string::npos ||
        upper_opcode.find("FCMP") != std::string::npos) {
        // Check for half-precision first
        if (upper_opcode.find("HADD") != std::string::npos ||
            upper_opcode.find("HFMA") != std::string::npos ||
            upper_opcode.find("HMUL") != std::string::npos ||
            upper_opcode.find("HSET") != std::string::npos) {
            return InstructionType::FP16;
        }
        // Check for double-precision
        if (upper_opcode.find("DADD") != std::string::npos ||
            upper_opcode.find("DMUL") != std::string::npos ||
            upper_opcode.find("DFMA") != std::string::npos ||
            upper_opcode.find("DSUB") != std::string::npos ||
            upper_opcode.find("DDIV") != std::string::npos) {
            return InstructionType::DP;
        }
        return InstructionType::FP;
    }

    // Integer operations (assuming anything not explicitly FP/MEM/BRANCH/CALL/RET is INT by default)
    // This is a broad category, may need refinement based on specific ISAs
    if (upper_opcode.find("ADD") != std::string::npos ||
        upper_opcode.find("SUB") != std::string::npos ||
        upper_opcode.find("MUL") != std::string::npos ||
        upper_opcode.find("DIV") != std::string::npos ||
        upper_opcode.find("MOD") != std::string::npos ||
        upper_opcode.find("AND") != std::string::npos ||
        upper_opcode.find("OR") != std::string::npos ||
        upper_opcode.find("XOR") != std::string::npos ||
        upper_opcode.find("NOT") != std::string::npos ||
        upper_opcode.find("SHL") != std::string::npos ||
        upper_opcode.find("SHR") != std::string::npos ||
        upper_opcode.find("SEL") != std::string::npos || // Select instruction
        upper_opcode.find("MOV") != std::string::npos ||
        upper_opcode.find("LEA") != std::string::npos ||
        upper_opcode.find("IMUL") != std::string::npos ||
        upper_opcode.find("ISCADD") != std::string::npos ||
        upper_opcode.find("ICMP") != std::string::npos) {
        return InstructionType::INT;
    }

    // Specialized Functional Units (SFU)
    if (upper_opcode.find("RCP") != std::string::npos ||
        upper_opcode.find("RSQ") != std::string::npos ||
        upper_opcode.find("SIN") != std::string::npos ||
        upper_opcode.find("COS") != std::string::npos ||
        upper_opcode.find("EX2") != std::string::npos ||
        upper_opcode.find("LOG2") != std::string::npos ||
        upper_opcode.find("SQRT") != std::string::npos ||
        upper_opcode.find("DIV") != std::string::npos) { // Some DIVs might go to SFU
        return InstructionType::SFU;
    }

    // Tensor Core Operations
    if (upper_opcode.rfind("HMMA", 0) == 0 || upper_opcode.rfind("IMMA", 0) == 0) {
        return InstructionType::TENSOR;
    }

    // Placeholder for SPECIALIZED_UNIT_X_OP if specific opcodes are known
    // For example:
    // if (upper_opcode.find("SPEC1_OP") != std::string::npos) {
    //     return InstructionType::SPECIALIZED_UNIT_1;
    // }

    return InstructionType::UNKNOWN;
}


kernel_trace_t::kernel_trace_t() {
    kernel_name = "Empty";
    shmem_base_addr = 0;
    local_base_addr = 0;
    binary_verion = 0;
    trace_verion = 0;
}

void inst_memadd_info_t::base_stride_decompress(
    unsigned long long base_address, int stride,
    const std::bitset<WARP_SIZE> &mask) {
    bool first_bit1_found = false;
    bool last_bit1_found = false;
    unsigned long long addra = base_address;
    for (int s = 0; s < WARP_SIZE; s++) {
        if (mask.test(s) && !first_bit1_found) {
            first_bit1_found = true;
            addrs[s] = base_address;
        } else if (first_bit1_found && !last_bit1_found) {
            if (mask.test(s)) {
                addra += stride;
                addrs[s] = addra;
            } else
                last_bit1_found = true;
        } else
            addrs[s] = 0;
    }
}

void inst_memadd_info_t::base_delta_decompress(
    unsigned long long base_address, const std::vector<long long> &deltas,
    const std::bitset<WARP_SIZE> &mask) {
    bool first_bit1_found = false;
    long long last_address = 0;
    unsigned delta_index = 0;
    for (int s = 0; s < 32; s++) {
        if (mask.test(s) && !first_bit1_found) {
            addrs[s] = base_address;
            first_bit1_found = true;
            last_address = base_address;
        } else if (mask.test(s) && first_bit1_found) {
            assert(delta_index < deltas.size());
            addrs[s] = last_address + deltas[delta_index++];
            last_address = addrs[s];
        } else
            addrs[s] = 0;
    }
}

bool inst_trace_t::parse_from_string(std::string trace,
                                      unsigned trace_version) {
    std::stringstream ss;
    ss.str(trace);

    std::string temp;

    // Start Parsing

    if (trace_version < 3) {
        // for older trace version, read the tb ids and ignore
        unsigned threadblock_x = 0, threadblock_y = 0, threadblock_z = 0,
                 warpid_tb = 0;

        ss >> std::dec >> threadblock_x >> threadblock_y >> threadblock_z >>
            warpid_tb;
    }

    ss >> std::hex >> m_pc;
    ss >> std::hex >> mask;

    std::bitset<WARP_SIZE> mask_bits(mask);

    ss >> std::dec >> reg_dsts_num;
    assert(reg_dsts_num <= MAX_DST);
    for (unsigned i = 0; i < reg_dsts_num; ++i) {
        ss >> temp;
        sscanf(temp.c_str(), "R%d", &reg_dest[i]);
    }

    ss >> opcode;

    ss >> reg_srcs_num;
    assert(reg_srcs_num <= MAX_SRC);
    for (unsigned i = 0; i < reg_srcs_num; ++i) {
        ss >> temp;
        sscanf(temp.c_str(), "R%d", &reg_src[i]);
    }

    // parse mem info
    unsigned address_mode = 0;
    unsigned mem_width = 0;

    ss >> mem_width;

    if (mem_width > 0) // then it is a memory inst
    {
        memadd_info = new inst_memadd_info_t();

        // read the memory width from the opcode, as nvbit can report it incorrectly
        std::vector<std::string> opcode_tokens = get_opcode_tokens();
        memadd_info->width = get_datawidth_from_opcode(opcode_tokens);

        ss >> std::dec >> address_mode;
        if (address_mode == address_format::list_all) {
            // read addresses one by one from the file
            for (int s = 0; s < WARP_SIZE; s++) {
                if (mask_bits.test(s))
                    ss >> std::hex >> memadd_info->addrs[s];
                else
                    memadd_info->addrs[s] = 0;
            }
        } else if (address_mode == address_format::base_stride) {
            // read addresses as base address and stride
            unsigned long long base_address = 0;
            int stride = 0;
            ss >> std::hex >> base_address;
            ss >> std::dec >> stride;
            memadd_info->base_stride_decompress(base_address, stride, mask_bits);
        } else if (address_mode == address_format::base_delta) {
            unsigned long long base_address = 0;
            std::vector<long long> deltas;
            // read addresses as base address and deltas
            ss >> std::hex >> base_address;
            for (int s = 0; s < WARP_SIZE; s++) {
                if (mask_bits.test(s)) {
                    long long delta = 0;
                    ss >> std::dec >> delta;
                    deltas.push_back(delta);
                }
            }
            memadd_info->base_delta_decompress(base_address, deltas, mask_bits);
        }
    }
    // Finish Parsing

    return true;
}

trace_parser::trace_parser(const char *kernellist_filepath) {
    kernellist_filename = kernellist_filepath;
}

std::vector<trace_command> trace_parser::parse_commandlist_file() {
    std::ifstream fs;
    fs.open(kernellist_filename);

    if (!fs.is_open()) {
        std::cout << "Unable to open file: " << kernellist_filename << std::endl;
        exit(1);
    }

    std::string directory(kernellist_filename);
    const size_t last_slash_idx = directory.rfind('/');
    if (std::string::npos != last_slash_idx) {
        directory = directory.substr(0, last_slash_idx);
    }

    std::string line, filepath;
    std::vector<trace_command> commandlist;
    while (!fs.eof()) {
        getline(fs, line);
        if (line.empty())
            continue;
        else if (line.substr(0, 10) == "MemcpyHtoD") {
            trace_command command;
            command.command_string = line;
            command.m_type = command_type::cpu_gpu_mem_copy;
            commandlist.push_back(command);
        } else if (line.substr(0, 6) == "kernel") {
            trace_command command;
            command.m_type = command_type::kernel_launch;
            filepath = directory + "/" + line;
            command.command_string = filepath;
            commandlist.push_back(command);
        }
        // ignore gpu_to_cpu_memory_cpy
    }

    fs.close();
    return commandlist;
}

void trace_parser::parse_memcpy_info(const std::string &memcpy_command,
                                      size_t &address, size_t &count) {
    std::vector<std::string> params;
    split(memcpy_command, params, ',');
    assert(params.size() == 3);
    std::stringstream ss;
    ss.str(params[1]);
    ss >> std::hex >> address;
    ss.clear();
    ss.str(params[2]);
    ss >> std::dec >> count;
}

kernel_trace_t *trace_parser::parse_kernel_info(
    const std::string &kerneltraces_filepath) {

    kernel_trace_t *kernel_info = new kernel_trace_t;
    if (kerneltraces_filepath.rfind(".gz") == std::string::npos) //trace is not .gz - JH
    {
        std::cout << "File is not compressed: " << kerneltraces_filepath << std::endl;
        exit(1);
    }
    kernel_info->ifs = new igzstream;
    igzstream *ifs = kernel_info->ifs;
    ifs->open(kerneltraces_filepath.c_str());

    std::cout << "Processing kernel " << kerneltraces_filepath << std::endl;

    std::string line;

    while (!ifs->eof()) {
        getline(*ifs, line);

        if (line.length() == 0) {
            continue;
        } else if (line[0] == '#') {
            // the trace format, ignore this and assume fixed format for now
            break; // the begin of the instruction stream
        } else if (line[0] == '-') {
            std::stringstream ss;
            std::string string1, string2;

            ss.str(line);
            ss.ignore();
            ss >> string1 >> string2;

            if (string1 == "kernel" && string2 == "name") {
                const size_t equal_idx = line.find('=');
                kernel_info->kernel_name = line.substr(equal_idx + 2);
            } else if (string1 == "kernel" && string2 == "id") {
                sscanf(line.c_str(), "-kernel id = %d", &kernel_info->kernel_id);
            } else if (string1 == "grid" && string2 == "dim") {
                sscanf(line.c_str(), "-grid dim = (%d,%d,%d)", &kernel_info->grid_dim_x,
                       &kernel_info->grid_dim_y, &kernel_info->grid_dim_z);
            } else if (string1 == "block" && string2 == "dim") {
                sscanf(line.c_str(), "-block dim = (%d,%d,%d)", &kernel_info->tb_dim_x,
                       &kernel_info->tb_dim_y, &kernel_info->tb_dim_z);
            } else if (string1 == "shmem" && string2 == "=") {
                sscanf(line.c_str(), "-shmem = %d", &kernel_info->shmem);
            } else if (string1 == "nregs") {
                sscanf(line.c_str(), "-nregs = %d", &kernel_info->nregs);
            } else if (string1 == "cuda" && string2 == "stream") {
                sscanf(line.c_str(), "-cuda stream id = %lu",
                       &kernel_info->cuda_stream_id);
            } else if (string1 == "binary" && string2 == "version") {
                sscanf(line.c_str(), "-binary version = %d",
                       &kernel_info->binary_verion);
            } else if (string1 == "nvbit" && string2 == "version") {
                const size_t equal_idx = line.find('=');
                kernel_info->nvbit_verion = line.substr(equal_idx + 1);

            } else if (string1 == "accelsim" && string2 == "tracer") {
                sscanf(line.c_str(), "-accelsim tracer version = %d",
                       &kernel_info->trace_verion);

            } else if (string1 == "shmem" && string2 == "base_addr") {
                const size_t equal_idx = line.find('=');
                ss.str(line.substr(equal_idx + 1));
                ss >> std::hex >> kernel_info->shmem_base_addr;

            } else if (string1 == "local" && string2 == "mem") {
                const size_t equal_idx = line.find('=');
                ss.str(line.substr(equal_idx + 1));
                ss >> std::hex >> kernel_info->local_base_addr;
            }
            std::cout << line << std::endl;
            continue;
        }
    }

    // do not close the file ifs, the kernel_finalizer will close it
    return kernel_info;
}

void trace_parser::kernel_finalizer(kernel_trace_t *trace_info) {
    assert(trace_info);
    assert(trace_info->ifs);
    trace_info->ifs->close();
    delete trace_info->ifs;
    delete trace_info;
}

void trace_parser::get_next_threadblock_traces(
    std::vector<std::vector<inst_trace_t> *> threadblock_traces,
    unsigned trace_version, igzstream *ifs) {
    for (unsigned i = 0; i < threadblock_traces.size(); ++i) {
        threadblock_traces[i]->clear();
    }

    unsigned block_id_x = 0, block_id_y = 0, block_id_z = 0;
    bool start_of_tb_stream_found = false;

    unsigned warp_id = 0;
    unsigned insts_num = 0;
    unsigned inst_count = 0;

    while (!ifs->eof()) {
        std::string line;
        std::stringstream ss;
        std::string string1, string2;

        getline(*ifs, line);

        if (line.length() == 0) {
            continue;
        } else {
            ss.str(line);
            ss >> string1 >> string2;
            if (string1 == "#BEGIN_TB") {
                if (!start_of_tb_stream_found) {
                    start_of_tb_stream_found = true;
                } else
                    assert(0 &&
                           "Parsing error: thread block start before the previous one "
                           "finishes");
            } else if (string1 == "#END_TB") {
                assert(start_of_tb_stream_found);
                break; // end of TB stream
            } else if (string1 == "thread" && string2 == "block") {
                assert(start_of_tb_stream_found);
                sscanf(line.c_str(), "thread block = %d,%d,%d", &block_id_x,
                       &block_id_y, &block_id_z);
            } else if (string1 == "warp") {
                // the start of new warp stream
                assert(start_of_tb_stream_found);
                sscanf(line.c_str(), "warp = %d", &warp_id);
            } else if (string1 == "insts") {
                assert(start_of_tb_stream_found);
                sscanf(line.c_str(), "insts = %d", &insts_num);
                threadblock_traces[warp_id]->resize(
                    insts_num); // allocate all the space at once
                inst_count = 0;
            } else {
                assert(start_of_tb_stream_found);
                threadblock_traces[warp_id]
                    ->at(inst_count)
                    .parse_from_string(line, trace_version);
                inst_count++;
            }
        }
    }
}

void process_trace_directory(const std::string& directory_path, const std::string& output_features_dir) {
    std::vector<KernelRepWarp> representative_warps_data;
    int kernel_counter = 0; // To assign kernel numbers sequentially

    // Create the output directory if it doesn't exist
    if (!std::filesystem::exists(output_features_dir)) {
        std::filesystem::create_directories(output_features_dir);
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory_path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".gz") {
            std::string kernel_trace_filepath = entry.path().string();
            kernel_counter++; // Increment kernel number for each .gz file

            trace_parser parser(kernel_trace_filepath.c_str());
            kernel_trace_t* kernel_info = parser.parse_kernel_info(kernel_trace_filepath);

            // Map to store instruction type counts for each warp
            // warp_id -> map<InstructionType, count>
            std::map<unsigned, std::map<InstructionType, int>> warp_instruction_distributions;
            unsigned global_warp_counter = 0;

            unsigned ctaSize = kernel_info->tb_dim_x * kernel_info->tb_dim_y * kernel_info->tb_dim_z;
            unsigned numCTAs = kernel_info->grid_dim_x * kernel_info->grid_dim_y * kernel_info->grid_dim_z;
            unsigned warps_per_cta = (ctaSize + WARP_SIZE - 1) / WARP_SIZE; // Ceiling division

            // Loop through all CTAs
            for (unsigned cta_idx = 0; cta_idx < numCTAs; ++cta_idx) {
                std::vector<std::vector<inst_trace_t>*> threadblock_traces;
                for (unsigned i = 0; i < warps_per_cta; i++) {
                    threadblock_traces.push_back(new std::vector<inst_trace_t>());
                }

                parser.get_next_threadblock_traces(threadblock_traces,
                                                    kernel_info->trace_verion,
                                                    kernel_info->ifs);

                // Process traces for each warp in the current thread block
                for (unsigned warp_idx_in_cta = 0; warp_idx_in_cta < warps_per_cta; ++warp_idx_in_cta) {
                    if (!threadblock_traces[warp_idx_in_cta]->empty()) {
                        unsigned global_warp_id = global_warp_counter++;

                        // Initialize counts for this warp
                        if (warp_instruction_distributions.find(global_warp_id) == warp_instruction_distributions.end()) {
                            for (int i = static_cast<int>(InstructionType::INT); i <= static_cast<int>(InstructionType::UNKNOWN); ++i) {
                                warp_instruction_distributions[global_warp_id][static_cast<InstructionType>(i)] = 0;
                            }
                        }

                        for (const auto& inst : *(threadblock_traces[warp_idx_in_cta])) {
                            InstructionType type = inst.classify_instruction_type();
                            warp_instruction_distributions[global_warp_id][type]++;
                        }
                    }
                }

                // Cleanup for this CTA's traces
                for (auto vecPtr : threadblock_traces) {
                    delete vecPtr;
                }

                // Check for end of file after processing a CTA
                if (kernel_info->ifs->eof()) {
                    break;
                }
            }


            // Save the instruction distributions for this kernel to a file
            std::string output_filename = output_features_dir + "/" + entry.path().filename().string() + ".features.txt";
            std::ofstream feature_file(output_filename);
            if (!feature_file.is_open()) {
                std::cerr << "Error: Could not open feature file " << output_filename << std::endl;
                exit(1);
            }

            feature_file << "KernelID: " << kernel_counter << std::endl;
            for (const auto& pair : warp_instruction_distributions) {
                unsigned warp_id = pair.first;
                const auto& counts = pair.second;
                feature_file << "WarpID: " << warp_id;
                for (int i = static_cast<int>(InstructionType::INT); i <= static_cast<int>(InstructionType::UNKNOWN); ++i) {
                    feature_file << " " << counts.at(static_cast<InstructionType>(i));
                }
                feature_file << std::endl;
            }
            feature_file.close();

            std::cout << "Generated features for " << kernel_trace_filepath << " in " << output_filename << std::endl;

            // Cleanup for this kernel
            parser.kernel_finalizer(kernel_info);
        }
    }
}
// Example main function (you would integrate this into your build system)
int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <directory_with_gz_traces> <output_features_directory>" << std::endl;
        return 1;
    }

    std::string trace_directory = argv[1];
    std::string output_features_directory = argv[2];

    process_trace_directory(trace_directory, output_features_directory);

    return 0;
}