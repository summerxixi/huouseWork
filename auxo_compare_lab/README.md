# Auxo 三版本对比工作区

这个目录的目的很明确：把三个版本放到同一套数据、同一套 workload、同一套结果记录方式下跑，避免直接拿不同入口硬比。

三个版本分别是：

- versions/auxo_other：原始参考仓库代码，保留它自己的 Auxo / AuxoPro / GSS_Chain 入口
- versions/auxo_before：参考原始仓库后整理出的第一版实现
- versions/auxo_optimized：在 auxo_before 基础上进一步优化后的版本

## 目录约定

```
auxo_compare_lab/
  README.md
  results/
  scripts/
  shared_data/
  versions/
    auxo_before/
    auxo_optimized/
    auxo_other/
```

说明：

- shared_data 是三份代码共同使用的数据源
- versions/auxo_before/datas 和 versions/auxo_optimized/datas 会链接到 shared_data
- versions/auxo_other/data/lkml 会链接到 shared_data

这样做的好处是：只要 shared_data 不变，三份代码看到的输入就一定一致。

## 这套对比怎么分

建议拆成三种实验，不要混着看。

### 1. 三份代码横向对比

目标：比较三个版本在同一 workload 下的总体表现。

推荐 workload：

- optimized：运行 Test2 / Test4
- other compare：运行 `--compare --test 1/2/3/4`，使用同一份 rawdata、truth 和查询文件

比较重点：

- 插入耗时
- 边查询耗时
- 入度查询耗时
- 出度查询耗时
- 内存占用

说明：

- before / optimized 的输出格式是一致的，便于直接比
- other 的输出里同时包含 Auxo、AuxoPro、GSS_Chain，做横向对比时只抽取 Auxo 那一列

### 2. before 和 optimized 的前后对比

目标：只看你自己的优化前后差异。

推荐优先看：

- Test4：整体 workload 下的查询和插入表现
- Test3：插入和内存变化

如果你要突出某个优化点，最好单独做分组测试：

- 只看单叶子扩展
- 只看双份 value 存储
- 只看 rehash

### 3. before 和 other 的前后对比

目标：看你的第一版实现和原始参考仓库之间的差异。

这里要注意：

- other 仓库是论文式 benchmark，默认一次跑三种结构
- before 是单独的 PET / Block 体系
- 所以这个对比更适合看同类指标，而不是直接比较程序总运行时长

最稳妥的做法是：

- 看 before 的 Test4 输出
- 看 other 的 Auxo 输出
- 统一用同一份 shared_data
- 统一跑 3 到 5 次，取中位数

## 推荐命令

### before

在这个目录下执行：

    ./scripts/run_before.sh 4

如果你要跑插入和内存：

    ./scripts/run_before.sh 3

如果你要跑性能测试集合：

    ./scripts/run_before.sh 1

### optimized

    ./scripts/run_optimized.sh 2 0
    ./scripts/run_optimized.sh 2 1
    ./scripts/run_optimized.sh 4 0
    ./scripts/run_optimized.sh 4 1

或者：

    ./scripts/run_optimized.sh 3
    ./scripts/run_optimized.sh 1

### other（同口径 compare 模式）

    ./scripts/run_other_compare.sh 2
    ./scripts/run_other_compare.sh 1
    ./scripts/run_other_compare.sh 3
    ./scripts/run_other_compare.sh 4

如果你还想保留原仓库自己的三结构 benchmark，也可以继续用：

    ./scripts/run_other.sh

## 结果存放

每次运行后，日志会放到 results 目录下，对应各自版本的子目录里。

建议你记录这几类数据：

- 平均插入时间
- 平均 edge query 时间
- 平均 indegree query 时间
- 平均 outdegree query 时间
- 内存使用

如果你后面要写实验报告，建议固定成下面这个表头：

- version
- workload
- run_id
- insert_avg_us
- edge_avg_us
- indegree_avg_us
- outdegree_avg_us
- rss_mb
- notes

## 最推荐的实验流程

1. 先跑 before、optimized、other compare 的 Test1，确认多数据集性能趋势一致。
2. 再跑 optimized、other compare 的 Test2，看查询正确性是否一致。
3. 再跑 before、optimized、other compare 的 Test3，看插入和内存变化。
4. 最后跑 before、optimized、other compare 的 Test4，看完整 workload 的正确性和性能。
5. 如果要看并行收益，固定 `optimized` 再用 `--parallel 0/1` 对比 Test1/Test4。
4. 每组实验重复 3 到 5 次，最后取中位数。

## 口径说明

三个仓库的内部统计口径并不完全一致，所以你最好同时保留两类指标：

- 仓库内部输出的平均耗时和内部内存统计
- 外部工具记录的最大常驻内存，例如 /usr/bin/time -v

这样最后写结论会更稳，不会因为统计口径不同被质疑。