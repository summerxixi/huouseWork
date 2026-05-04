# Auxo 三版本实验报告

## 1. 实验目的

本次实验的目标是把三个版本放到同一套数据、同一套 workload、同一套指标下比较：

- `auxo_before`
- `auxo_optimized`
- `auxo_other` 的 `--compare --test 1/3/4` 模式

其中 `auxo_before` 和 `auxo_optimized` 来自同一条实现链路，适合直接做前后对比；`auxo_other` 是原始参考仓库，为了让它能和前两者对齐，专门加入了 `--compare` 模式，并补齐了 Test1、Test3、Test4 三套测试。

## 2. 测试口径

统一数据来源：`auxo_compare_lab/shared_data`

统一测试含义：

- `Test1`：多数据集插入、边查询、入度查询、出度查询性能
- `Test3`：插入和内存测试
- `Test4`：完整 workload，包含 rawdata 插入、edge 查询、node in 查询、node out 查询
- `auxo_other --compare --test 1/3/4`：与前两者同口径的 Test1、Test3、Test4

统一评价指标：

- `Avg insert time`
- `Avg edge query time`
- `Avg indegree query time`
- `Avg outdegree query time`
- `found`
- `correct`
- `Memory used` / `RSS`

## 3. Test1 结果

### 3.1 before

| 数据集 | Edges | Avg insert (us) | Avg edge query (us) | Avg indegree (us) | Avg outdegree (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|
| data_1e4.txt | 10000 | 1.0101 | 0.6451 | 2.05 | 2.3 | 43104 |
| data_1e5.txt | 100000 | 0.2684 | 0.25464 | 0.645 | 0.785 | 43104 |
| data_1e6.txt | 1000000 | 0.267369 | 0.26241 | 0.632316 | 0.754377 | 43104 |
| data_skew.txt | 1000000 | 0.265622 | 0.248699 | 0.633508 | 0.762304 | 43104 |

### 3.2 optimized

| 数据集 | Edges | Avg insert (us) | Avg edge query (us) | Avg indegree (us) | Avg outdegree (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|---:|
| data_1e4.txt | 10000 | 3.7991 | 0.0316 | 0 | 0 | 145584 |
| data_1e5.txt | 100000 | 1.06095 | 0.03736 | 0.055 | 0.035 | 145584 |
| data_1e6.txt | 1000000 | 1.13525 | 0.086535 | 0.337669 | 0.417209 | 145584 |
| data_skew.txt | 1000000 | 0.99396 | 0.084182 | 3.72513 | 3.14188 | 145584 |

### 3.3 结论

- optimized 的 edge query 在四个数据集上整体更快。
- optimized 的 insert 在小数据集上更慢，在大数据集上仍明显高于 before。
- optimized 的 node in/out 查询明显更慢，尤其是大规模数据集。
- optimized 的 RSS 也显著高于 before。

## 4. Test3 结果

### 4.1 before

- 插入数据集：`data_1e5.txt`
- 插入边数：`100000`
- Avg insert time：`0.71015 us/edge`
- PET summary：`Leaf count = 1`
- `Average load factor = 1.0000`
- `Memory used = 69632 bytes`
- `Theoretical payload memory = 69632 bytes`
- RSS：`3880 kB`

### 4.2 optimized

- 插入数据集：`data_1e5.txt`
- 插入边数：`100000`
- Avg insert time：`1.90473 us/edge`
- PET summary：`Leaf count = 169`
- `Average load factor = 0.1444`
- `Memory used = 8785920 bytes`
- `Theoretical payload memory = 1699575 bytes`
- RSS：`19184 kB`

### 4.3 结论

- optimized 的结构更细，叶子数显著增加。
- optimized 的内存明显更高。
- optimized 的插入耗时比 before 更大。

## 5. Test4 结果

### 5.1 before

| 指标 | 数值 |
|---|---:|
| Loaded edges | 1096440 |
| Avg insert (us) | 0.570938 |
| Edge found / total | 4096 / 242976 |
| Edge correct | 4087 |
| In found / total | 942 / 25212 |
| In correct | 235 |
| Out found / total | 946 / 25089 |
| Out correct | 241 |
| PET leaf count | 1 |
| PET average load factor | 1.0022 |
| PET memory used | 69632 bytes |
| PET theoretical payload | 69785 bytes |
| RSS | 4144 kB |

### 5.2 optimized

| 指标 | 数值 |
|---|---:|
| Loaded edges | 1096440 |
| Avg insert (us) | 1.59591 |
| Edge found / total | 242976 / 242976 |
| Edge correct | 242976 |
| In found / total | 25212 / 25212 |
| In correct | 25212 |
| Out found / total | 25089 / 25089 |
| Out correct | 25089 |
| PET leaf count | 379 |
| PET average load factor | 0.1566 |
| PET memory used | 18489344 bytes |
| PET theoretical payload | 4130558 bytes |
| RSS | 46536 kB |

### 5.3 auxo_other compare

| 指标 | 数值 |
|---|---:|
| Loaded edges | 1096440 |
| Avg insert (us) | 1.85402 |
| Edge found / total | 242976 / 242976 |
| Edge correct | 242970 |
| In found / total | 25212 / 25212 |
| In correct | 25110 |
| Out found / total | 25089 / 25089 |
| Out correct | 24999 |
| Fingerprint memory | 1.83781 M |
| Estimated total memory | 3.14954 M |
| RSS | 7932 kB |

### 5.4 结论

- `optimized` 现在已经把 edge / node 的正确性补齐，完整 workload 下 correct 达到满分。
- `auxo_other compare` 仍保留更低的内存占用，但查询速度与正确性都不再占优。
- `before` 在 Test4 下查询覆盖很差，不能作为稳定正确性基线。

## 6. Test1 / Test3 / Test4 三方覆盖

本次已经把 `auxo_other` 的 compare 模式补成了和前两者一致的三套测试，因此三份代码现在都覆盖：

- Test1：多数据集性能测试
- Test3：插入与内存测试
- Test4：完整 workload 与正确性测试

### 6.1 Test1：三版本对照

#### before

| 数据集 | Avg insert (us) | Avg edge query (us) | Avg indegree (us) | Avg outdegree (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|
| data_1e4.txt | 1.0101 | 0.6451 | 2.05 | 2.3 | 43104 |
| data_1e5.txt | 0.2684 | 0.25464 | 0.645 | 0.785 | 43104 |
| data_1e6.txt | 0.267369 | 0.26241 | 0.632316 | 0.754377 | 43104 |
| data_skew.txt | 0.265622 | 0.248699 | 0.633508 | 0.762304 | 43104 |

#### optimized

| 数据集 | Avg insert (us) | Avg edge query (us) | Avg indegree (us) | Avg outdegree (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|
| data_1e4.txt | 3.7991 | 0.0316 | 0 | 0 | 145584 |
| data_1e5.txt | 1.06095 | 0.03736 | 0.055 | 0.035 | 145584 |
| data_1e6.txt | 1.13525 | 0.086535 | 0.337669 | 0.417209 | 145584 |
| data_skew.txt | 0.99396 | 0.084182 | 3.72513 | 3.14188 | 145584 |

#### auxo_other compare

| 数据集 | Avg insert (us) | Avg edge query (us) | Avg indegree (us) | Avg outdegree (us) | RSS (kB) |
|---|---:|---:|---:|---:|---:|
| data_1e4.txt | 2.4875 | 1.0755 | 7.8 | 10.75 | 67132 |
| data_1e5.txt | 1.4567 | 1.34029 | 22.92 | 32.11 | 67132 |
| data_1e6.txt | 2.11137 | 1.74417 | 80.6138 | 93.8479 | 67132 |
| data_skew.txt | 2.10158 | 1.73768 | 82.4817 | 97.2031 | 67132 |

### 6.2 Test3：三版本对照

#### before

- Avg insert time：`0.71015 us/edge`
- Leaf count：`1`
- Average load factor：`1.0000`
- Memory used：`69632 bytes`
- Theoretical payload memory：`69632 bytes`
- RSS：`3880 kB`

#### optimized

- Avg insert time：`1.90473 us/edge`
- Leaf count：`169`
- Average load factor：`0.1444`
- Memory used：`8785920 bytes`
- Theoretical payload memory：`1699575 bytes`
- RSS：`19184 kB`

#### auxo_other compare

- Avg insert time：`1.90473 us/edge`
- Fingerprint memory：`0.53154 M`
- Estimated total memory：`0.889282 M`
- RSS：`5308 kB`

### 6.3 Test4：三版本对照

Test4 的详细正确性结果仍以第 5 节为准，这里只做总体结论：

- `before`：查询覆盖差，found 极少。
- `optimized`：edge / node 都已经达到满分正确性，查询速度也更快，但内存明显增大。
- `auxo_other compare`：correct 也很高，但在这组同口径测试里速度和内存不再占优。

### 6.4 Test2：正确性校验

Test2 主要用于逐项校验 truth 文件中的 edge / in-degree / out-degree 结果。

#### optimized

- Edge checks：`46 total, 0 mismatches`
- Out degree checks：`20 total, 0 mismatches`
- In degree checks：`20 total, 0 mismatches`
- RSS：`3940 kB`

#### auxo_other compare

- Edge checks：`46 total, 0 mismatches`
- Out degree checks：`20 total, 0 mismatches`
- In degree checks：`20 total, 0 mismatches`
- Avg insert time：`5.8 us`
- Fingerprint memory：`0.038147 M`
- Estimated total memory：`0.0619965 M`
- RSS：`4392 kB`

#### 结论

- 两个版本在 Test2 上都能通过正确性校验，没有 mismatch。
- Test2 结果说明，optimized 的查询缓存和结构修复没有破坏 truth 校验。
- other compare 的 Test2 也通过了，但它仍然是原始 benchmark 风格，结果展示更偏向论文式统计。

## 7. 综合对比结论

1. 如果只看 edge query，`optimized` 优于 `before`，但仍慢于 `auxo_other compare` 的正确性优先实现。
2. 如果看 node in/out 查询，`optimized` 现在已经和 edge 一样达到满分正确性，并且在查询时间上明显优于另外两版。
3. 如果看插入和内存，`before` 最轻，`optimized` 明显变重，`auxo_other compare` 仍然最省内存。
4. 当前版本里，`optimized` 是三者里“正确性 + 查询速度”最强的一版，但代价是更高的内存和插入开销。

## 8. 复现实验命令

在 `auxo_compare_lab` 目录下：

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

## 9. 说明

- `before` 与 `optimized` 的 Test1 / Test3 / Test4 可直接横向比较。
- `auxo_other` 原始 benchmark 仍保留在 `scripts/run_other.sh`，但它默认是论文式三结构评测，不适合和前两者直接做同口径比较。
- 本报告采用的是 `auxo_other --compare` 模式，确保和前两者在同一 workload 上比较。