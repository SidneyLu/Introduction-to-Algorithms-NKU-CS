import os
import numpy as np
import matplotlib.pyplot as plt

def read_fasta(file_path):
    """解析 FASTA 文件，返回以序列 ID 为键、碱基字符串为值的字典"""
    sequences = {}
    current_id = None
    current_seq = []
    
    if not os.path.exists(file_path):
        raise FileNotFoundError(f"File not found: {file_path}")
        
    with open(file_path, 'r', encoding='utf-8') as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            if line.startswith('>'):
                if current_id:
                    sequences[current_id] = "".join(current_seq)
                # 提取第一个分节符前的核心ID，例如从 >geneid:800513|... 中提取 geneid:800513
                # 并将所有的符号规范化，确保在图表中作为纯英文ID显示
                current_id = line[1:].replace('|', ' ').replace(',', ' ').split()[0]
                current_seq = []
            else:
                # 过滤可能存在的回车、空格并统一转大写
                current_seq.append(line.replace(" ", "").replace("\r", "").upper())
        if current_id:
            sequences[current_id] = "".join(current_seq)
            
    return sequences

def calculate_identity(seq1, seq2):
    """计算两条对齐后序列的字符完全匹配率（包含空位的一致性）"""
    if len(seq1) != len(seq2):
        return 0.0
    matches = sum(1 for a, b in zip(seq1, seq2) if a == b)
    return (matches / len(seq1)) * 100

def seqs_to_matrix(seq_dict, ids, base_map):
    """将文本序列集转换为数字矩阵，便于 matplotlib 进行二维网格绘图"""
    max_len = max(len(seq_dict[sid]) for sid in ids)
    matrix = np.zeros((len(ids), max_len))
    for row_idx, sid in enumerate(ids):
        seq = seq_dict[sid]
        for col_idx, char in enumerate(seq):
            matrix[row_idx, col_idx] = base_map.get(char, 5) # 异常字符归为 N (5)
    return matrix

def run_validation():
    # 配置文件路径
    truth_file = "truth2.txt"
    cpu_file = "sample2_cpu_out.txt"
    cuda_file = "sample2_cuda_out.txt"

    print("[1/4] Loading and parsing FASTA alignment results...")
    try:
        truth = read_fasta(truth_file)
        cpu_out = read_fasta(cpu_file)
        cuda_out = read_fasta(cuda_file)
    except FileNotFoundError as e:
        print(f"❌ Error: {e}")
        print("Please ensure the script and the four txt files are in the same directory.")
        return

    # 2. 一致性校验：你的 CPU 路线 vs CUDA 路线
    print("\n[2/4] Validating Consistency: CPU Serial vs CUDA GPU Parallel...")
    all_pass = True
    if cpu_out.keys() != cuda_out.keys():
        print("❌ Warning: Sequence ID sets do not match between CPU and CUDA outputs!")
        all_pass = False
    
    for seq_id in cpu_out:
        if seq_id in cuda_out:
            if cpu_out[seq_id] == cuda_out[seq_id]:
                print(f"  - Sequence [{seq_id}]: Byte-by-byte match PASSED! ✅")
            else:
                print(f"  - Sequence [{seq_id}]: ❌ Mismatch found between CPU and CUDA outputs.")
                all_pass = False
        else:
            print(f"  - Sequence [{seq_id}]: ❌ Missing in CUDA output.")
            all_pass = False
            
    if all_pass:
        print("🎉 Perfect! Your CPU and CUDA implementations achieved 100% byte-by-byte consistency.")
    else:
        print("⚠️ Warning: Heterogeneous computing divergence detected. Please check GPU synchronization or atomic operations.")

    # 3. 交叉评测：你的算法 vs EMBL-EBI 官方原版 MUSCLE 结果
    print("\n[3/4] Cross-Evaluation: Your Implementation vs EMBL-EBI Reference (Truth)...")
    common_ids = sorted(list(cpu_out.keys() & truth.keys()))
    
    for seq_id in common_ids:
        len_mine = len(cpu_out[seq_id])
        len_truth = len(truth[seq_id])
        identity = calculate_identity(cpu_out[seq_id], truth[seq_id])
        print(f"  - Sequence [{seq_id}]:")
        print(f"    * Reference Length: {len_truth} bp | Your Length: {len_mine} bp")
        print(f"    * Position-wise Sequence Identity: {identity:.2f}%")

    if not common_ids:
        print("❌ Error: No common sequence IDs found. Cannot generate plot.")
        return

    # 4. 纯 Matplotlib 英文矩阵热图绘制
    print("\n[4/4] Generating Alignment Visual Map using Matplotlib (English Only)...")
    
    # 定义编码映射（0: Gap-, 1: A, 2: C, 3: G, 4: T, 5: N）
    base_map = {'-': 0, 'A': 1, 'C': 2, 'G': 3, 'T': 4, 'N': 5}
    
    mat_truth = seqs_to_matrix(truth, common_ids, base_map)
    mat_my_impl = seqs_to_matrix(cpu_out, common_ids, base_map)

    # 创建标准画布
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(13, 6.5))
    
    # 建立离散颜色映射表（灰色代表空位Gap，A/C/G/T对应经典高对比色）
    from matplotlib.colors import ListedColormap
    colors = ["#E8E8E8", "#2ECC71", "#3498DB", "#F1C40F", "#E74C3C", "#95A5A6"]
    custom_cmap = ListedColormap(colors)

    # 绘图子函数
    def draw_heatmap(ax, matrix, title, show_xlabel=False):
        # 使用 pcolormesh 绘制矩阵，全英文渲染
        mesh = ax.pcolormesh(matrix, cmap=custom_cmap, vmin=0, vmax=5, edgecolors='none')
        ax.set_title(title, fontsize=12, fontweight='bold', pad=10)
        
        # 配置 Y 轴（物种/基因标签）
        ax.set_yticks(np.arange(len(common_ids)) + 0.5)
        ax.set_yticklabels(common_ids, fontsize=9)
        ax.set_ylabel("Plant rbcL Gene ID", fontsize=10)
        ax.invert_yaxis()  # 让第一条序列显示在最上方
        
        # 配置 X 轴（比对位点索引）
        if show_xlabel:
            ax.set_xlabel("Alignment Position Index", fontsize=10)
            ax.tick_params(axis='x', labelsize=9)
        else:
            ax.set_xticks([]) # 隐藏顶图的X轴以释放空间

    # 分别绘制基准真值图和你的实现图 (全部采用英文标签)
    draw_heatmap(ax1, mat_truth, "", show_xlabel=False)
    draw_heatmap(ax2, mat_my_impl, "", show_xlabel=True)

    
    # 自动微调各组件间距
    plt.tight_layout()
    
    # 输出图片到本地
    output_filename = "alignment.png"
    plt.savefig(output_filename, dpi=300, bbox_inches='tight')
    print(f"📊 Visualization completed! Publication-grade image saved to: '{output_filename}'")
    plt.show()

if __name__ == "__main__":
    run_validation()