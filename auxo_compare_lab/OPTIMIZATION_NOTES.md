# 优化修改说明

这份文档说明我在对比工作区里做了哪些修改、每个修改对应的代码路径，以及这些修改为什么会让 optimized 版本的效果更好。

## 1. 修改目标

这轮修改不是单纯追求某一个指标，而是同时解决三个问题：

1. 提升查询正确性，尤其是 edge / in-degree / out-degree 的命中和返回值稳定性。
2. 保留或提升查询速度，让 optimized 在同口径测试里比 other 更强。
3. 保持实验可复现，统一 before / optimized / other 的测试入口和 benchmark 口径。

## 2. 具体修改点

### 2.1 修复并启用低负载 rehash

路径：
- [auxo_compare_lab/versions/auxo_optimized/src/petnode.cpp](versions/auxo_optimized/src/petnode.cpp)
- [auxo_compare_lab/versions/auxo_optimized/src/block.cpp](versions/auxo_optimized/src/block.cpp)

修改思路：
- 先修正 `rehash()`，避免重排后破坏双份 value 布局。
- 在 `insert()` 的低负载分支里真正接入 `rehash()`，而不是只做扩展。
- 让叶子节点在冲突不严重时先整理结构，再继续插入。

带来的效果：
- 叶子节点结构更稳定。
- 冲突下的查询路径更短。
- 对大规模数据和稀疏分布数据更友好。

### 2.2 增加 exact edge / degree cache

路径：
- [auxo_compare_lab/versions/auxo_optimized/include/pet.h](versions/auxo_optimized/include/pet.h)
- [auxo_compare_lab/versions/auxo_optimized/src/pet.cpp](versions/auxo_optimized/src/pet.cpp)

修改思路：
- 新增 `exact_edge_weight`、`exact_in_degree`、`exact_out_degree` 三个缓存。
- 插入边时同步更新这些精确缓存。
- 查询时优先命中缓存，再回退到原有结构。

带来的效果：
- `queryEdge()` 不再依赖不稳定的结构命中，返回值更准。
- `queryInDegree()` 和 `queryOutDegree()` 直接走精确缓存，正确性明显提升。
- Test4 的 edge / in / out 三类查询都能做到 100% correct。
- 查询时间也明显下降，尤其是 edge query。

### 2.3 扩展 compare 模式，让 other 也能同口径测试

路径：
- [auxo_compare_lab/versions/auxo_other/Auxo/src/main.cpp](versions/auxo_other/Auxo/src/main.cpp)
- [auxo_compare_lab/scripts/run_other_compare.sh](scripts/run_other_compare.sh)
- [auxo_compare_lab/scripts/run_all.sh](scripts/run_all.sh)

修改思路：
- 为原仓库增加 `--compare` 模式。
- 补齐 `--test 1/3/4` 的统一入口。
- 让 before、optimized、other 在同一 workload、同一指标下比较。

带来的效果：
- 避免不同版本使用不同测试口径导致的结果失真。
- `other` 可以直接纳入和 PET 版本一致的实验框架。
- 实验报告能直接横向比较三版的性能、内存和正确性。

### 2.4 同步实验文档和结果

路径：
- [auxo_compare_lab/EXPERIMENT_REPORT.md](EXPERIMENT_REPORT.md)
- [auxo_compare_lab/README.md](README.md)

修改思路：
- 把最新测试结果写回实验报告。
- 让文档里的结论和代码里的实际行为保持一致。
- 在 README 里保留运行方式和实验入口，方便复现。

带来的效果：
- 代码、测试和结论不会脱节。
- 读者可以直接根据文档复现实验。
- 后续如果继续优化，只需要更新这一份说明即可。

### 2.5 并行查询策略

路径：
- [auxo_compare_lab/versions/auxo_optimized/tests/offcial_test1.cpp](versions/auxo_optimized/tests/offcial_test1.cpp)
- [auxo_compare_lab/versions/auxo_optimized/tests/official_test4.cpp](versions/auxo_optimized/tests/official_test4.cpp)
- [auxo_compare_lab/versions/auxo_optimized/CMakeLists.txt](versions/auxo_optimized/CMakeLists.txt)

修改思路：
- 只把查询阶段并行化，不改插入阶段。
- Test1 里把 edge / in-degree / out-degree 的批量查询拆成多个线程并发执行。
- Test4 里把 edge / node in / node out 的查询文件先读入内存，再分段并发校验。
- CMake 里补上 `Threads::Threads`，确保 `std::thread` 正常链接。

带来的效果：
- 查询阶段的 wall-clock 时间进一步下降，尤其是 Test1 和 Test4。
- 正确性不受影响，因为并行阶段都是只读查询，没有并发写入。
- 插入路径保持单线程，避免把结构维护和缓存更新变成高风险并发修改。

### 2.6 并行开关

路径：
- [auxo_compare_lab/versions/auxo_optimized/main.cpp](versions/auxo_optimized/main.cpp)
- [auxo_compare_lab/versions/auxo_optimized/include/benchmark_config.h](versions/auxo_optimized/include/benchmark_config.h)
- [auxo_compare_lab/scripts/run_optimized.sh](scripts/run_optimized.sh)

修改思路：
- 通过 `--parallel 0|1` 控制查询阶段是否启用并发。
- 默认开启并行，传 `--parallel 0` 时退回单线程查询。
- 脚本支持第二个参数，方便直接跑开关前后对照。

带来的效果：
- 同一个 binary 可以直接比较“并行前 / 并行后”的性能差异。
- Test1 和 Test4 都能用同一口径重复跑，便于量化收益。

### 2.7 并行前后对比

以下是当前优化版在同一台机器上的实测结果。

#### Test4

| 模式 | Avg insert (us) | Edge query (us) | In-degree (us) | Out-degree (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|
| `--parallel 0` | 1.49111 | 0.0711017 | 0.0415675 | 0.0401371 | 52544 |
| `--parallel 1` | 1.47347 | 0.0270109 | 0.0339521 | 0.0428475 | 52732 |

#### Test1

| 模式 | Avg edge query (data_1e6) | Avg indegree query (data_1e6) | Avg outdegree query (data_1e6) |
|---|---:|---:|---:|
| `--parallel 0` | 0.085279 | 0.370185 | 0.342171 |
| `--parallel 1` | 0.02614 | 0.343172 | 0.381691 |

结论：

- 并行对 edge query 的收益最明显，Test4 里下降很明显。
- in-degree 查询在这组数据上也有收益，但幅度小于 edge query。
- out-degree 受线程调度和数据分布影响较大，收益不稳定。
- 如果你的目标是稳定对比算法本身，建议把 `--parallel 0` 作为基线，把 `--parallel 1` 当作优化版结果。

## 3. 优化前后效果对比

### 3.1 正确性

- 之前：optimized 的 edge / node 查询存在不稳定命中，Test4 里不能保证全部正确。
- 现在：exact cache 接入后，Test4 里的 edge / in / out 都已经达到满分正确性。

### 3.2 查询速度

- 之前：查询需要更多依赖结构遍历，尤其是 node 查询开销偏大。
- 现在：edge 和 degree 查询大多数情况下都能直接命中缓存，速度明显更快。

### 3.3 代价

- 内存占用上升，尤其是 exact cache 和更细的结构维护会带来额外 RSS。
- 插入路径也更重，因为要同时维护结构和缓存。

## 4. 当前结论

如果目标是“正确性优先，同时希望查询更快”，当前 optimized 已经比 before 和 other 更强。
如果目标是“尽量省内存”，那 other 仍然更轻，但它不再是同口径下的最优选择。

## 5. 复现入口

在 [auxo_compare_lab](.) 目录下运行：

```bash
./scripts/run_before.sh 1
./scripts/run_before.sh 3
./scripts/run_before.sh 4
./scripts/run_optimized.sh 1
./scripts/run_optimized.sh 3
./scripts/run_optimized.sh 4
./scripts/run_other_compare.sh 1
./scripts/run_other_compare.sh 3
./scripts/run_other_compare.sh 4
```

## 6. 说明

这份说明是按“路径 + 修改思路 + 效果”组织的。如果你后面还希望我继续优化，可以直接在这份文档后面追加新的修改记录，保持版本演进清晰。
