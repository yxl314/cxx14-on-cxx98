# 安全策略（Security Policy）

## 支持版本

| 版本 | 状态 |
|---|---|
| 8.1.x（当前） | ✅ 接收安全修复 |
| 8.0.x | ⚠️ 仅关键修复（升级到 8.1） |
| < 8.0 | ❌ 不再维护 |

## 报告方式

**请勿通过公开 issue 报告安全漏洞。** 使用以下私有渠道：

1. GitHub Security Advisory（推荐）：仓库 → Security → *Report a vulnerability*；
2. 邮件：`security@<项目维护域>`（维护者发布时替换为真实地址）。

报告请包含：受影响版本/commit、平台与编译器、最小复现（含 `-std=c++98` 编译命令）、
影响面（内存安全 / 异常安全 / 并发 / 资源耗尽）、是否可被下游静默触发。
**72 小时内**确认收到，**30 天内**给出修复或缓解方案；修复版本按
`docs/VERSIONING.md` 的 SemVer 规则发布（安全修复走 PATCH）。

## 范围

本库是 header-only 的 C++14 标准库子集实现（C++98 语法），安全关注点：

- **UB / 内存安全**：指针、分配器、`shared_ptr` 控制块、容器失效语义；
- **异常安全**：强/基本/不抛出保证（`docs/test-contract/` 契约 A 类）；
- **并发安全**：`mutex` / `condition_variable` / `future` / `atomic` 的 happens-before 与
  数据竞争（TSan 下验证）；
- **资源耗尽**：异常传播路径上的泄漏、迭代器越界。

## 不适用范围

- 与宿主标准库**行为差异**（契约里已分类为 B/C/D 的已知偏差，见
  `docs/test-contract/*.md`）——属设计边界，不是安全漏洞；
- 编译器/标准库自身缺陷（请上报上游 GCC/Clang/MSVC）；
- 使用 C++11+ 语法在本库上的编译错误——本库只承诺 C++98 语法；
- 未按 `docs/source-distribution.md` 打包造成的安装污染（属打包问题）。
