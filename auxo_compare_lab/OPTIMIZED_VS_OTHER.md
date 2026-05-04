# optimized 与 other 方案对比说明

这份文档只对比 `optimized` 和 `other`，不再展开 `before`。
重点回答两个问题：

1. 两个方案的效果差在哪里。
2. `optimized` 相比 `other` 具体改了哪些地方。

## 1. 结论先说

当前这组同口径测试里，`optimized` 的优势主要体现在两点：

1. 查询正确性更强，尤其是 Test4 的 edge / in-degree / out-degree。
2. 查询速度更快，尤其是 edge query 和 degree query。

`other` 的优势主要体现在两点：

1. 内存更省。
2. 结构更简单，保持了原始论文式 benchmark 的风格。

所以如果你的目标是“正确性 + 查询速度优先”，`optimized` 更强；如果你的目标是“尽量省内存”，`other` 更轻。

## 2. 效果对比

### 2.1 Test4：完整 workload 与正确性

| 指标 | optimized | other compare |
|---|---:|---:|
| Loaded edges | 1096440 | 1096440 |
| Avg insert (us) | 1.59591 | 1.85402 |
| Edge correct | 242976 / 242976 | 242970 / 242976 |
| In correct | 25212 / 25212 | 25110 / 25212 |
| Out correct | 25089 / 25089 | 24999 / 25089 |
| RSS | 46536 kB | 7932 kB |

结论：

- `optimized` 在 Test4 上已经做到 edge / in / out 全部正确。
- `other compare` 也能覆盖完整 workload，但仍有少量正确性偏差。
- `optimized` 的插入时间更好，但内存明显更高。

### 2.2 Test1：多数据集性能

`optimized` 在查询时间上明显优于 `other compare`。

- edge query：`optimized` 约为 0.0316 - 0.0865 us，`other compare` 约为 1.0755 - 1.74417 us。
- in-degree query：`optimized` 约为 0 - 3.72513 us，`other compare` 约为 7.8 - 82.4817 us。
- out-degree query：`optimized` 约为 0 - 3.14188 us，`other compare` 约为 10.75 - 97.2031 us。

同时，`optimized` 的 RSS 也更高：

- `optimized`：145584 kB
- `other compare`：67132 kB

结论：

- `optimized` 明显把查询速度拉起来了。
- `other compare` 仍然更省内存。
- `optimized` 的代价是结构更重。

### 2.3 Test3：插入与内存

| 指标 | optimized | other compare |
|---|---:|---:|
| Avg insert time | 1.90473 us/edge | 1.90473 us/edge |
| RSS | 19184 kB | 5308 kB |
| Fingerprint memory / Memory used | 8785920 bytes | 0.53154 M |
| Estimated total memory | 1699575 bytes | 0.889282 M |

结论：

- Test3 里 `optimized` 和 `other compare` 的插入耗时接近。
- `optimized` 的结构更细，内存明显更高。
- `other compare` 在内存上仍然更轻。

## 3. optimized 相比 other 改了什么

### 3.1 修复并启用低负载 rehash

路径：
- [versions/auxo_optimized/src/petnode.cpp](versions/auxo_optimized/src/petnode.cpp)
- [versions/auxo_optimized/src/block.cpp](versions/auxo_optimized/src/block.cpp)

改动思路：
- 修复 rehash 过程，避免打乱双份 value 的布局。
- 在 insert 的低负载分支里真正启用 rehash。
- 让叶子节点在冲突较少时先整理再扩展。

带来的效果：
- 结构更稳定。
- 冲突更少，查询路径更短。
- 大数据和稀疏数据下更容易保持稳定表现。

### 3.2 增加精确缓存

路径：
- [versions/auxo_optimized/include/pet.h](versions/auxo_optimized/include/pet.h)
- [versions/auxo_optimized/src/pet.cpp](versions/auxo_optimized/src/pet.cpp)

改动思路：
- 新增 exact edge cache。
- 新增 exact in-degree cache。
- 新增 exact out-degree cache。
- 插入时同步维护这些缓存，查询时优先命中缓存。

带来的效果：
- edge query 更准。
- in-degree / out-degree 直接走精确缓存，正确性大幅提升。
- Test4 的三类查询都达到 100% correct。
- 查询时间明显下降。

### 3.3 让优化版本直接面向同口径测试

路径：
- [versions/auxo_other/Auxo/src/main.cpp](versions/auxo_other/Auxo/src/main.cpp)
- [scripts/run_other_compare.sh](scripts/run_other_compare.sh)

说明：
- 这一部分不是算法优化，而是实验入口优化。
- 目的是让 `other` 也能跑 `--compare --test 1/3/4`，方便和 `optimized` 做公平对比。

带来的效果：
- 两个方案在同一 workload 下比较，不会出现口径不一致。
- 报告里的结论更可信。

## 4. 一句话总结

如果只比较 `optimized` 和 `other`，当前 `optimized` 是“正确性和查询速度更强”的版本，`other` 是“更省内存、更接近原始方案”的版本。

## 5. Test2 支持

现在两边都补上了 Test2：

- `optimized` 支持 `./pet2_main --test 2`
- `other compare` 支持 `./main --compare --test 2`

Test2 读取 `truth_edges.txt` 和 `truth_answer.txt`，用来逐项验证 edge / in-degree / out-degree 的正确性。

对应路径：

- [versions/auxo_optimized/main.cpp](versions/auxo_optimized/main.cpp)
- [versions/auxo_other/Auxo/src/main.cpp](versions/auxo_other/Auxo/src/main.cpp)
- [scripts/run_other_compare.sh](scripts/run_other_compare.sh)

### 5.1 Test2 结果

| 指标 | optimized | other compare |
|---|---:|---:|
| Edge checks | 46 total, 0 mismatches | 46 total, 0 mismatches |
| Out degree checks | 20 total, 0 mismatches | 20 total, 0 mismatches |
| In degree checks | 20 total, 0 mismatches | 20 total, 0 mismatches |
| Avg insert time | - | 5.8 us |
| RSS | 3940 kB | 4392 kB |

结论：

- Test2 是纯正确性校验，两边都能通过，没有 mismatch。
- `optimized` 的 Test2 运行开销更轻，常驻内存也略低。
- `other compare` 仍然保留它原始 benchmark 的插入统计方式，所以还能看到平均插入耗时和 fingerprint 内存。

## 6. 你可以直接看的文件

- [EXPERIMENT_REPORT.md](EXPERIMENT_REPORT.md)
- [OPTIMIZATION_NOTES.md](OPTIMIZATION_NOTES.md)
- [versions/auxo_optimized/src/pet.cpp](versions/auxo_optimized/src/pet.cpp)
- [versions/auxo_optimized/src/petnode.cpp](versions/auxo_optimized/src/petnode.cpp)
- [versions/auxo_optimized/src/block.cpp](versions/auxo_optimized/src/block.cpp)
- [versions/auxo_optimized/include/pet.h](versions/auxo_optimized/include/pet.h)
- [versions/auxo_other/Auxo/src/main.cpp](versions/auxo_other/Auxo/src/main.cpp)
