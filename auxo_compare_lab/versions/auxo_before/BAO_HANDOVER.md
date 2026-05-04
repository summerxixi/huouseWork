# bao 项目精简交接与对比
## 运行命令
在 bao 根目录执行：
进入构建目录并编译
- mkdir -p build
- cd build
- cmake ..
- cmake --build . -j

2. 运行
- ./pet2_main

当前运行输出示例：
- Edge weight from node1 to node3: 24
- In-degree of node3: 31

cd /home/ltf/AI/aHouseWork/bao/build  //修改为自己的路径 build  
cmake --build . -j

默认演示（原逻辑）
./pet2_main

跑 Test1 性能测试
./pet2_main --test 1

跑 Test3 插入与内存测试
./pet2_main --test 3

查看帮助
./pet2_main --help



## 1. 项目结构梳理
- main.cpp: 最小演示入口，构建 Auxo<string>，执行插入与查询。
- include/auxo.h + src/auxo.cpp: 对外接口层（模板类 Auxo），内部调用 Pet。
- include/pet.h + src/pet.cpp: PET 树管理层，负责路由、扩展、全局查询聚合。
- include/petnode.h + src/petnode.cpp: PET 树节点，维护一个 Block；插入失败时触发 rehash 或上抛扩展。
- include/block.h + src/block.cpp: 底层存储块，核心为候选桶插入、指纹压缩存储、边权/入度/出度查询。
- tests/: 若干测试与示例代码。
- datas/: 数据与数据生成脚本（原有 .bat 为 Windows 脚本）。

## 2. 与原版 Auxo 的区别（Auxo-main/Auxo）
对比对象：AI/aHouseWork/Auxo-main/Auxo/src 下实现。

1. 架构差异
- 原版 Auxo: 以矩阵篮子 + 树化拆分为主，包含 Auxo / AuxoPro / GSS_Chain 三套结构并行对比。
- 本 bao: 以 PET 分层树 + Block 为主，Auxo 只是 Pet 的模板包装接口。

2. 数据组织差异
- 原版 Auxo: 每个 basket 内维护 srcFig/dstFig/idx/weight，按候选位置写入，冲突后向下拆分矩阵节点。
- 本 bao: 每个 PetNode 持有一个 Block，Block 用位压缩数组存 src/dst 指纹和 value，冲突时先 rehash，失败后触发树扩展。

3. 指标与目标差异
- 原版 Auxo: 主程序强调吞吐和内存对比（三方法同场评测）。
- 本 bao: 当前 main 以功能演示为主（插入、边查询、入度查询），调试统计在 debugPrint 内。

4. 实现复杂度差异
- 原版 Auxo: 参数较多（width/cols/candiNum/fpl），适合做实验对比。
- 本 bao: 接口更简洁，工程上更偏模块化（Auxo/Pet/PetNode/Block 分层清晰）。

## 3. Linux 适配修改（本次已完成）
1. 修复入口文件跨平台 include
- main.cpp 去掉了错误的 ../tests 路径引用，改为只保留必要头。

2. 修复 Linux 编译告警
- src/pet.cpp 将 uint64_t 的 printf 从 %llu 改为 PRIu64 宏，避免 GCC 下格式不匹配。

3. 补充 Linux 数据脚本
- 新增 datas/gen_data.sh
- 新增 datas/big_data.sh
- 两个脚本已可执行（chmod +x）。

## 4. Linux 编译与运行
在 bao 根目录执行：

1. 编译
- mkdir -p build
- cd build
- cmake ..
- cmake --build . -j

2. 运行
- ./pet2_main

当前运行输出示例：
- Edge weight from node1 to node3: 24
- In-degree of node3: 31



## 5. 后续建议
1. 若要复现原版 Auxo 的实验风格，可在 main 增加参数解析与批量数据输入。
2. 若要做严格对比，统一数据集与统计口径（吞吐、内存、查询延迟）。
3. 将 Windows 的 .bat 脚本逐步替换为 .sh，避免跨平台维护成本。
