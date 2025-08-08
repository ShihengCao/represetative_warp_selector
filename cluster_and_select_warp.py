import os
import re
import numpy as np
from sklearn.cluster import MiniBatchKMeans
# No more json import needed!

# Define the InstructionType enum mapping from C++ for feature vector parsing
INSTRUCTION_TYPES = [
    "INT", "FP", "FP16", "DP", "SFU", "TENSOR", "MEM_LOAD", "MEM_STORE",
    "BRANCH", "CALL", "RET", "SPECIALIZED_UNIT_1", "SPECIALIZED_UNIT_2",
    "SPECIALIZED_UNIT_3", "SPECIALIZED_UNIT_4", "SPECIALIZED_UNIT_5",
    "SPECIALIZED_UNIT_6", "SPECIALIZED_UNIT_7", "SPECIALIZED_UNIT_8", "UNKNOWN"
]
NUM_FEATURE_DIMENSIONS = len(INSTRUCTION_TYPES)

class KernelRepWarp:
    def __init__(self, kernel_number, rep_warp_idx):
        self.kernelNumber = kernel_number
        self.repWarpIdx = rep_warp_idx

    # No to_dict() needed anymore for text export

    def __repr__(self):
        return f"KernelRepWarp(kernelNumber={self.kernelNumber}, repWarpIdx={self.repWarpIdx})"

def parse_feature_file(filepath):
    """
    Parses a .features.txt file and returns kernel ID and a dictionary
    of warp_id to feature_vector.
    """
    warp_features = {}
    kernel_id = None
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if line.startswith("KernelID:"):
                kernel_id = int(line.split(":")[1].strip())
            elif line.startswith("WarpID:"):
                parts = line.split()
                warp_id = int(parts[1])
                # Features start from the 3rd element (index 2)
                features = [int(x) for x in parts[2:]]
                if len(features) != NUM_FEATURE_DIMENSIONS:
                    print(f"Warning: Feature vector for WarpID {warp_id} in {filepath} has incorrect dimension. Expected {NUM_FEATURE_DIMENSIONS}, got {len(features)}. Skipping.")
                    continue
                warp_features[warp_id] = np.array(features, dtype=float)
    return kernel_id, warp_features

def find_representative_warp(warp_features_dict, n_clusters=5):
    """
    Performs clustering and finds the warp closest to the cluster center for each cluster.
    Returns the warp_id for the representative warp of the largest cluster.
    """
    if not warp_features_dict:
        return None

    warp_ids = list(warp_features_dict.keys())
    # Normalize feature vectors to prevent large counts from dominating
    features_list = [v / np.sum(v) if np.sum(v) > 0 else v for v in warp_features_dict.values()]
    features_array = np.array(features_list)

    if len(warp_ids) == 1:
        # Only one warp, it's the representative
        return warp_ids[0]

    # Ensure n_clusters is not greater than the number of samples
    n_clusters = min(n_clusters, len(warp_ids))
    if n_clusters == 0: # Handle cases where there might be no valid data
        return None

    # Using MiniBatchKMeans for potentially faster processing on large datasets
    kmeans = MiniBatchKMeans(n_clusters=n_clusters, random_state=42, n_init=10)
    kmeans.fit(features_array)

    closest_warps = []
    for i in range(n_clusters):
        cluster_center = kmeans.cluster_centers_[i]
        # Find the warp closest to this cluster center
        distances = np.linalg.norm(features_array - cluster_center, axis=1)
        closest_warp_idx_in_array = np.argmin(distances)
        closest_warps.append(warp_ids[closest_warp_idx_in_array])

    # Find the largest cluster and its representative warp
    unique_labels, counts = np.unique(kmeans.labels_, return_counts=True)
    largest_cluster_idx = np.argmax(counts)
    representative_warp_id = closest_warps[largest_cluster_idx]

    return representative_warp_id

def save_kernel_rep_warps_txt(data, output_filepath):
    """
    Saves a list of KernelRepWarp objects to a plain text file.
    Format: "kernelNumber repWarpIdx" per line
    """
    with open(output_filepath, 'w') as f:
        for krw in data:
            f.write(f"{krw.kernelNumber} {krw.repWarpIdx}\n")
    print(f"Representative warps saved to {output_filepath}")


def main(features_directory, output_txt_file):
    all_kernel_rep_warps = []
    for filename in os.listdir(features_directory):
        if filename.endswith(".features.txt"):
            filepath = os.path.join(features_directory, filename)
            kernel_id, warp_features = parse_feature_file(filepath)
            if kernel_id is not None and warp_features:
                rep_warp_idx = find_representative_warp(warp_features)
                if rep_warp_idx is not None:
                    all_kernel_rep_warps.append(KernelRepWarp(kernel_id, rep_warp_idx))
                    print(f"Kernel {kernel_id}: Representative Warp ID = {rep_warp_idx}")
                else:
                    print(f"Could not find representative warp for Kernel {kernel_id} in {filename}")
            else:
                print(f"Could not parse kernel ID or no warp features found in {filename}")

    # Sort the results by kernelNumber for consistent output
    all_kernel_rep_warps.sort(key=lambda x: x.kernelNumber)

    # Save to plain text file
    save_kernel_rep_warps_txt(all_kernel_rep_warps, output_txt_file)

    print("\nDecoded KernelRepWarp data (as will be in TXT):")
    for krw in all_kernel_rep_warps:
        print(f"Kernel {krw.kernelNumber}:")
        print(f"  kernelNumber: {krw.kernelNumber}")
        print(f"  repWarpIdx: {krw.repWarpIdx}")


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description="Generate representative warps for kernels based on instruction distribution.")
    parser.add_argument("features_directory", type=str,
                        help="Path to the directory containing .features.txt files generated by the C++ code.")
    parser.add_argument("output_txt_file", type=str,
                        help="Path to the output plain text file for representative warps.")

    args = parser.parse_args()

    main(args.features_directory, args.output_txt_file)