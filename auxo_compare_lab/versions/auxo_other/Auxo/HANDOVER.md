# Auxo 项目精简交接文档

## 1. 项目用途
本项目用于对比 3 种图流结构在同一数据集上的性能：
1. Auxo
2. AuxoPro
3. GSS_Chain

当前程序重点输出两类指标：
1. 插入吞吐（edges/s）
2. 指纹内存占用（MB）

## 2. 目录速览
- src: 核心源码（main + 3 个结构实现）
- build: CMake 构建目录
- bin: 可执行文件 main
- result: 结果输出目录
- demo.sh: 示例运行脚本

## 3. 编译
在项目根目录执行：

```bash
mkdir -p build
cd build
cmake ..
make -j
```

编译成功后可执行文件在 bin/main。

## 4. 运行
示例（在 build 目录执行）：

```bash
cd ../bin
./main \
  -dataset ../../data/lkml/rawdata.txt \
  -result ../result/lkml.txt \
  -fpl 16 \
  -width 100 \
  -cols 4 \
  -candiNum 16
```

## 5. 参数说明（最小集）
- -dataset: 输入数据文件，格式为每行 s d w t
- -result: 输出结果文件
- -fpl: 指纹长度（fingerprint length）
- -width: 矩阵边长
- -cols: hash 地址长度相关参数
- -candiNum: 候选桶数量

## 6. 输出解读
结果文件会给出：
1. Auxo / AuxoPro / GSS_Chain 吞吐
2. 三者指纹内存占用

可用于快速比较速度与内存开销的权衡。

## 7. 常见问题
1. 数据文件打不开
- 检查 -dataset 路径是否相对当前执行目录正确。

2. 没有输出结果
- 检查 -result 指向目录是否存在且有写权限。

3. demo.sh 运行异常
- 示例脚本中的 result 路径建议写成 ../result/lkml.txt（而不是 ../result/lkml/txt）。

## 8. 交接建议
1. 固定一份标准数据集和参数作为基线。
2. 每次改动后记录吞吐和内存，便于回归对比。
3. 若要扩展评测，可在 main 中补充查询类指标（edgeQuery/nodeQuery）。
