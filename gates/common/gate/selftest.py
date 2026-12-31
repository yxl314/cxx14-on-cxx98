"""门禁工具 ``--selftest`` 的公共断言收集器（合成树正/反例自证）。

各工具逐条登记 (label, ok, detail)，由 :class:`SelfChecks` 统一打印
SELFTEST PASS/FAIL 并给出退出码。
"""

from .console import safe_print
from .layout import EXIT_FAIL, EXIT_OK


class SelfChecks:
    """收集自检用例；``report`` 打印统一小结并返回退出码。"""

    def __init__(self):
        self.items = []

    def expect(self, label, ok, detail=""):
        """登记一条自检用例；返回布尔结果便于调用处继续组合。"""
        ok = bool(ok)
        self.items.append((label, ok, detail))
        return ok

    def failed(self):
        return [item for item in self.items if not item[1]]

    def report(self, note=""):
        """打印 SELFTEST PASS/FAIL；有失败用例返回 EXIT_FAIL。"""
        failed = self.failed()
        if failed:
            safe_print("SELFTEST FAIL: %d/%d 用例失败"
                  % (len(failed), len(self.items)))
            for label, _ok, detail in failed:
                safe_print("  - %s%s"
                      % (label, ("（%s）" % detail) if detail else ""))
            return EXIT_FAIL
        safe_print("SELFTEST PASS: %d/%d 用例通过%s"
              % (len(self.items), len(self.items),
                 ("（%s）" % note) if note else ""))
        return EXIT_OK
