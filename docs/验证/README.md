# 验证报告索引（docs/验证/）

> 本目录保存各版本的模块审查报告（`<版本>/<module>.md`）、报告索引（`<版本>/README.md`）与三机严格验证报告（`<版本>-three-machine.md`）。
> 历史版本报告为快照，不回改旧计数；当前进行中版本见对应索引。

| 版本 | 属性族 / 主题 | 状态 | 报告索引 | 三机 / 验证记录 |
| --- | --- | --- | --- | --- |
| 1.1.10 | 类型 / 成员 / 模板属性 | 进行中（`ver1110/integration`） | [1.1.10/README.md](1.1.10/README.md) | 待打 tag 前执行；模块报告 `1.1.10/<module>.md` |
| 1.1.9 | 声明与链接 / ODR | 已发布（tag `1.1.9`，源码 `cc587924`；三机 3544 项次） | [1.1.9/README.md](1.1.9/README.md) | [1.1.9-three-machine.md](1.1.9-three-machine.md) |
| 1.1.8 | 标准属性 / 对齐 / TLS | 已发布（tag `1.1.8`；三机 3344 项次） | [1.1.8/README.md](1.1.8/README.md) | [1.1.8-three-machine.md](1.1.8-three-machine.md) |
| 1.1.7 | virtual / override / final | 已发布（tag `1.1.7`；三机 3224 项次） | [1.1.7/README.md](1.1.7/README.md) | [1.1.7-three-machine.md](1.1.7-three-machine.md) |
| 1.1.6 | constexpr / auto / 返回类型 | 已发布（tag `1.1.6`，源码 `5c568d4c`；三机 3072 项次） | [1.1.6/README.md](1.1.6/README.md) | [1.1.6-three-machine.md](1.1.6-three-machine.md) |
| 1.1.1–1.1.5 | 历史属性族（见路线图） | 已发布 | `1.1.1/`–`1.1.5/` | `1.1.1-three-machine.md` … `1.1.5-five-machine.md` |

- 模块报告格式：9 节 + 未执行声明（头部表、审计口径与 P 级、C++14 规范清单与对照、P0 修复、测试、验证、跨模块、遗留、结论）。
- 当前版本进行中：本机简单编译/测试；打 tag 前三机 8 配置严格验证；`九机验证报告.md`（根目录）仅 1.2.0 更新，保持 1.1.0 快照。
- 版本计划与审查口径：`docs/1.1.10计划书.md`、`接口属性审查范围.md`、`docs/接口属性版本路线图.md`、`交接文档.md`。
