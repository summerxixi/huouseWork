# optimized vs other 重新测试结果（2026-04-13）

本次只对比 `optimized` 和 `other compare`，并且把 `optimized` 的并行开关也测了：`--parallel 0` 和 `--parallel 1`。

说明：
- `optimized` 的 `--parallel 0` 表示关闭查询并行，`--parallel 1` 表示开启查询并行。
- `other compare` 没有并行开关，保持原样。
- Test3 不受并行开关影响，本次只保留一组优化版结果。

## 表1 Test1 多数据集性能对比

| 数据集 | 方案 | Avg insert (us) | Avg edge query (us) | Avg indegree (us) | Avg outdegree (us) | RSS (kB) |
|---|---|---:|---:|---:|---:|---:|
| data_1e4.txt | optimized `--parallel 0` | 5.3715 | 0.0268 | 0 | 0 | 214016 |
| data_1e4.txt | optimized `--parallel 1` | 4.9251 | 0.0955 | 0.05 | 0 | 214192 |
| data_1e4.txt | other compare | 1.3974 | 0.9592 | 6.9 | 10.35 | 67316 |
| data_1e5.txt | optimized `--parallel 0` | 0.93765 | 0.03658 | 0.25 | 0.265 | 214016 |
| data_1e5.txt | optimized `--parallel 1` | 0.92136 | 0.02357 | 0.23 | 0.035 | 214192 |
| data_1e5.txt | other compare | 1.43005 | 1.24846 | 20.075 | 31.06 | 67316 |
| data_1e6.txt | optimized `--parallel 0` | 1.27547 | 0.086015 | 0.508254 | 0.250125 | 214016 |
| data_1e6.txt | optimized `--parallel 1` | 1.25521 | 0.028394 | 0.343172 | 0.333167 | 214192 |
| data_1e6.txt | other compare | 2.19724 | 1.8532 | 79.7109 | 103.209 | 67316 |
| data_skew.txt | optimized `--parallel 0` | 1.0629 | 0.085302 | 2.93089 | 2.59267 | 214016 |
| data_skew.txt | optimized `--parallel 1` | 1.06553 | 0.025679 | 2.95393 | 2.49529 | 214192 |
| data_skew.txt | other compare | 2.22016 | 1.8506 | 81.2455 | 104.724 | 67316 |

结论：
- `optimized` 的 edge / degree 查询整体明显快于 `other compare`。
- 并行对 edge query 的收益最明显，尤其是 `data_1e6.txt`。
- `optimized` 的 RSS 明显高于 `other compare`，这是缓存和更细结构带来的代价。

## 表2 Test2 正确性校验

| 方案 | Edge checks | Out degree checks | In degree checks | Avg insert (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|
| optimized `--parallel 0` | 46 total, 0 mismatches | 20 total, 0 mismatches | 20 total, 0 mismatches | - | 4120 |
| optimized `--parallel 1` | 46 total, 0 mismatches | 20 total, 0 mismatches | 20 total, 0 mismatches | - | 4272 |
| other compare | 46 total, 0 mismatches | 20 total, 0 mismatches | 20 total, 0 mismatches | 8.16 | 4408 |

结论：
- Test2 上三者都能通过正确性校验，没有 mismatch。
- 并行开关不影响 Test2 的正确性。

## 表3 Test3 插入与内存

| 方案 | Avg insert (us/edge) | Leaf count | Average load factor | Memory used | Theoretical payload memory | RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|
| optimized `--parallel 0` | 1.4093 | 88 | 0.1136 | 11977856 bytes | 1699439 bytes | 28348 |
| other compare | 1.98759 | - | - | 0.53154 M | 0.889282 M | 5064 |

结论：
- `optimized` 的单边插入更快，但结构更细、常驻内存更高。
- `other compare` 的内存更省。
- Test3 不受并行开关影响，这里只保留一组 optimized 结果作为基线。

## 表4 Test4 完整 workload 与正确性

| 方案 | Loaded edges | Avg insert (us) | Edge correct | In correct | Out correct | PET leaf count | Average load factor | Memory used | Theoretical payload memory | RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| optimized `--parallel 0` | 1096440 | 1.49111 | 242976 / 242976 | 25212 / 25212 | 25089 / 25089 | 379 | 0.1566 | 18489344 bytes | 4173245 bytes | 64496 |
| optimized `--parallel 1` | 1096440 | 1.47347 | 242976 / 242976 | 25212 / 25212 | 25089 / 25089 | 379 | 0.1566 | 18489344 bytes | 4173245 bytes | 64628 |
| other compare | 1096440 | 1.84506 | 242970 / 242976 | 25110 / 25212 | 24999 / 25089 | - | - | 1.83781 M | 3.14954 M | 7876 |

结论：
- `optimized` 在 Test4 上 edge / in / out 都是 100% correct。
- 开启并行后，edge query 下降最明显，整体查询时间更低。
- `other compare` 仍然更省内存，但正确性和查询速度都不如 `optimized`。

## 表5 optimized 并行前后对比摘要

| Test | 指标 | `--parallel 0` | `--parallel 1` | 变化 |
|---|---|---:|---:|---:|
| Test1 | data_1e6 edge query (us) | 0.086015 | 0.028394 | 更快 |
| Test1 | data_1e6 indegree query (us) | 0.508254 | 0.343172 | 更快 |
| Test1 | data_1e6 outdegree query (us) | 0.250125 | 0.333167 | 略慢 |
| Test4 | edge query (us) | 0.0711017 | 0.0264429 | 更快 |
| Test4 | indegree query (us) | 0.0415675 | 0.0331588 | 更快 |
| Test4 | outdegree query (us) | 0.0401371 | 0.0276615 | 更快 |

结论：
- 并行开关对 edge query 的收益最大。
- Test4 中并行版整体更稳，查询更快。
- Test1 的 outdegree 在这组数据上波动更大，说明并行收益和数据分布有关。

## 总结

- 如果看“正确性 + 查询速度”，`optimized` 仍然优于 `other compare`。
- 如果看“并行前后”，`optimized --parallel 1` 对 edge / degree 查询有明显改善。
- 如果看“内存”，`other compare` 更轻。

## 相关文件

- [versions/auxo_optimized/main.cpp](versions/auxo_optimized/main.cpp)
- [versions/auxo_optimized/tests/offcial_test1.cpp](versions/auxo_optimized/tests/offcial_test1.cpp)
- [versions/auxo_optimized/tests/official_test4.cpp](versions/auxo_optimized/tests/official_test4.cpp)
- [versions/auxo_optimized/include/benchmark_config.h](versions/auxo_optimized/include/benchmark_config.h)
- [versions/auxo_optimized/CMakeLists.txt](versions/auxo_optimized/CMakeLists.txt)
- [versions/auxo_other/Auxo/src/main.cpp](versions/auxo_other/Auxo/src/main.cpp)
- [scripts/run_optimized.sh](scripts/run_optimized.sh)
- [scripts/run_other_compare.sh](scripts/run_other_compare.sh)
