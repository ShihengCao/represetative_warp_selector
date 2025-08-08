represetative warp selector for nvidia GPU
input: dir contains .gz trace files from accel-sim tracer
output: .bin boost file, the data struct(defined in trace_parser.h) is below 
```C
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
```
How to use
install and replace gzstream and boost path in makefile
```bash
make clean && make

./trace_processor.out /path/to/benchmark/traces outputs

python cluster_and_select_warp.py outputs benchmark.txt

./txt_to_boost_bin benchmark.txt rptv_warp_selector.bin
```
