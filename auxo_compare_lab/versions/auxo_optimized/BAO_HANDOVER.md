# bao 项目运行与优化说明

## 1. 怎么运行

在仓库根目录 `/home/ltf/AI/aHouseWork/Auxo` 下执行：

```bash
mkdir -p build
cd build
cmake ..
cmake --build . -j
```

运行方式：

```bash
./pet2_main
./pet2_main --test 1
./pet2_main --test 3
./pet2_main --test 4
./pet2_main --help
```

说明：
- 不带参数时运行默认演示，做两条插入和两次查询。
- `--test 1` 跑性能测试，读取 `datas/data_1e4.txt`、`datas/data_1e5.txt`、`datas/data_1e6.txt`、`datas/data_skew.txt`。
- `--test 3` 跑插入与内存测试。
- `--test 4` 跑真实数据与查询测试。
- 程序会在测试场景下自动兼容工作目录，避免从 `build/` 启动时找不到 `datas/`。

## 2. 代码结构

- `main.cpp`：程序入口，负责默认演示和测试参数分发。
- `include/auxo.h` / `src/auxo.cpp`：对外 API，模板包装层，负责字符串或整数节点到 32 位指纹的映射。
- `include/pet.h` / `src/pet.cpp`：PET 树管理层，负责定位叶子、触发扩展、聚合入度和出度查询。
- `include/petnode.h` / `src/petnode.cpp`：单个 PET 节点，内部持有一个 `Block`，负责叶子插入和叶子扩展。
- `include/block.h` / `src/block.cpp`：底层存储块，负责哈希候选桶、指纹压缩、权重存储、查询与再哈希。
- `tests/`：性能、内存和数据集测试入口。
- `datas/`：测试数据和生成脚本。

## 3. 已整理的优化点和对应位置

### 3.1 只对单个叶子节点扩展

这是当前已经生效的树扩展策略。插入失败时，不再整棵树一起扩展，而是只扩展命中的叶子节点。

- 入口判断在 `src/pet.cpp` 的 `Pet::insert`。
- 叶子扩展实现在 `src/petnode.cpp` 的 `PetNode::expand`。
- 原来的整树扩展逻辑还保留在 `src/pet.cpp` 的 `Pet::do_expand`，但当前插入路径不再走它。

### 3.2 低负载时优先 rehash

这部分是“已实现但当前未启用”的优化。逻辑上是在插入失败时，如果块负载还低，就先尝试重新散列，再决定是否上抛扩展。

- 再哈希实现：`src/block.cpp` 的 `Block::rehash`。
- 触发判断：`src/petnode.cpp` 的 `PetNode::insert`。
- 目前真正调用 `block->rehash()` 的代码是注释状态，所以这条优化还没有接到运行链路上。

### 3.3 value 双份存储，优化入度查询缓存局部性

这是当前已经生效的查询优化。`value_array` 里同时保存按行和按列的两份布局，入度查询直接读取列向副本，减少 cache miss。

- 数据结构说明在 `include/block.h`。
- 偏移计算在 `src/block.cpp` 的 `offset_extra`。
- 插入时双写在 `src/block.cpp` 的 `insert_normal`。
- 入度查询使用列向副本在 `src/block.cpp` 的 `queryInDegree`。
- 出度查询继续使用行向主数组在 `src/block.cpp` 的 `queryOutDegree`。

### 3.4 大数模糊化处理

这部分是实验性功能，代码已经写进 Block，但还没有完整的测试和外部调用链。

- 配置字段在 `include/block.h` 的 `k_fuzzy`。
- 模糊插入在 `src/block.cpp` 的 `insert_with_fuzzzy`。
- 模糊系数调整在 `src/block.cpp` 的 `setK`、`getK`、`fuzzy_handle`。
- 这部分目前更像实验预留，不建议当作稳定默认路径。

## 4. 当前可直接看到的运行结果

默认演示会插入 `node1 -> node2`、`node2 -> node3`、`node1 -> node3` 等边，然后查询：

- `node1 -> node3` 的边权
- `node3` 的入度

如果需要继续整理成更像 README 的版本，可以再补一份“编译依赖、测试说明、数据格式说明”。
