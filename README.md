Represetative warp selector for nvidia GPU. Using instruction distribution as warp features and using Kmean algorithm from sklearn to cluster.

Input: dir contains .gz trace files from [Accel-sim Tracer](https://github.com/accel-sim/accel-sim-framework/tree/2260456ea5e6a1420f5734f145a4b7d8ab1d4737) 

Output: .bin boost file, the data struct(defined in trace_parser.h) is below 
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
Install and replace gzstream and boost path in makefile
```bash
pip install numpy scikit-learn
```

```bash
make clean && make

./trace_processor.out /path/to/benchmark/traces outputs

python cluster_and_select_warp.py outputs benchmark.txt

./txt_to_boost_bin.out benchmark.txt rptv_warp_selector.bin
```

The warp index is across threadblock. For example:
```bash
TB 0 0 0 
warp 0 warp 1 warp 2 warp 3
TB 1 0 0
warp 0 warp 1 warp 2 warp 3
```
then warpIdx 5 mean warp 1 in TB 1 0 0  

About parse_result.py
after run gcom like
```bash
./bin/GCoM -w 1 -r represetative_warp_selector/rep_warp_out.bin -C configs/RTX2060.config -t ~/Benchmarks/GCoM_trace_samples/rtx2060/11.0/gemm_bench-tencore/inference_half_7680_1_2560_0_0/traces | tee result.txt
```
then run

```bash
python parse_result.py result.txt deepbench_gemm_gcom.csv
```

Not official support for [GCoM \[ISCA '22\]](https://doi.org/10.1145/3470496.3527384), [GCStack+GCScaler \[ISCA '25\]](https://doi.org/10.1145/3695053.3731068), [Accel-sim \[ISCA '20\]](hhttps://doi.org/10.1109/ISCA45697.2020.00047)  
See more details in:  
https://github.com/yonsei-hpcp/gcom   
https://github.com/yonsei-hpcp/gcstack_gcscaler  
https://github.com/accel-sim/accel-sim-framework 