# MiniOB 数据库内核扩展说明

本分支在 MiniOB 基础上完成以下中等难度功能：

- `ORDER BY`：支持单字段和多字段排序，支持 `ASC`、`DESC`、`WHERE` 条件以及多表查询结果排序。
- `CREATE UNIQUE INDEX`：记录索引的唯一属性，并在插入重复键时拒绝更新。
- 聚合函数：在原有 `SUM` 基础上补充 `COUNT`、`AVG`、`MIN`、`MAX`，用于 `GROUP BY` 和标量聚合查询。

## 主要实现

- SQL 语法和绑定：`src/observer/sql/parser`、`src/observer/sql/stmt`
- 排序逻辑算子和物理算子：`src/observer/sql/operator/order_by_*`
- 执行计划生成：`src/observer/sql/optimizer`
- 聚合器：`src/observer/sql/expr/aggregator.*`
- 唯一索引元数据和重复键检查：`src/observer/storage/index`
- 索引创建接口：`src/observer/storage/table`

## 本地验证

完整增量构建通过：

```bash
cmake --build /home/a/miniob-build --parallel 4
```

相关单元测试通过：

```text
aggregate_hash_table_test
expression_test
parser_test
```

集成测试脚本可正常执行以下用例，服务端无崩溃：

```text
basic
primary-group-by
primary-order-by
primary-unique
```

手工冒烟 SQL 位于 `tools/manual_smoke.sql`，在 WSL/Linux 下可以通过以下命令运行：

```bash
MINIOB_BUILD_DIR=/path/to/miniob-build bash tools/run_wsl_smoke.sh
```
