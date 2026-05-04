# optimized 和 other 的存储粒度对照表

结论先说：两者不是严格一一对应的块大小，只有“逻辑粒度”可以类比。

- optimized 的最小结构单元是一个 PET 叶子块，固定 64 x 64 个桶。
- other 的最小结构单元是一个 basket node，对应的矩阵大小由 width 决定，默认 width = 100，所以是 100 x 100 个桶。
- range、p_num、f_num 不是块尺寸，它们分别更接近路由/分裂、候选探测、指纹长度这些参数。

## 对照表

| 维度 | optimized | other compare | 对应关系 |
|---|---|---|---|
| 最小存储单元 | 一个 PET block | 一个 basket / Gbasket | 可以类比为“一个叶子存储单元”，但实现不同 |
| 单元边长 | 64 | width = 100 | 都表示二维矩阵边长，但 other 更大 |
| 单元总桶数 | 64 x 64 = 4096 | 100 x 100 = 10000 | other 的单元更粗，单个单元容量约为 optimized 的 2.44 倍 |
| 指纹位宽 | bits_used，根部默认 32，随深度变化 | f_num = 16 | 这两者更像“每个桶里存多少位摘要”，不是块大小 |
| 路由/分裂参数 | 4 叉树式按 src / dst 高位分裂 | range = 4 | 都影响结构如何继续分层，不直接决定单块容量 |
| 候选探测宽度 | 4 个子象限 / 叶子扩展 | p_num = 16 | 都会影响插入时的候选查找范围，但不是存储块规模 |
| 统计口径 | 叶子块数、load factor、memory used | matrixSize、memoryAllocated1/2/3 | 两边统计方式不同，不能直接用同一列数值硬比 |

## 直观理解

如果只看容量：

- optimized 一个块是 4096 个桶。
- other 一个 basket 是 10000 个桶。
- 所以 other 的单块更大，粒度更粗。

如果只看分层：

- optimized 是 PET 树，按 src / dst 的高位逐层切分。
- other 是矩阵加树形 bucket 组合，width 决定每层矩阵大小，range / p_num / f_num 决定路由和编码方式。

## 一句话结论

在“存储粒度”上，optimized 的一个块大致可以看作 other 的一个 basket 的同类概念，但 optimized 更小、更细；而 width、range、p_num、f_num 里，只有 width 能和块尺寸直接类比，其余都不是块大小。

## 相关代码

- [versions/auxo_optimized/include/block.h](versions/auxo_optimized/include/block.h)
- [versions/auxo_optimized/src/block.cpp](versions/auxo_optimized/src/block.cpp)
- [versions/auxo_other/Auxo/src/querysupportstruct.h](versions/auxo_other/Auxo/src/querysupportstruct.h)
- [versions/auxo_other/Auxo/src/Auxo.cpp](versions/auxo_other/Auxo/src/Auxo.cpp)
- [versions/auxo_other/Auxo/src/AuxoPro.cpp](versions/auxo_other/Auxo/src/AuxoPro.cpp)
- [versions/auxo_other/Auxo/src/GSS_Chain.cpp](versions/auxo_other/Auxo/src/GSS_Chain.cpp)
