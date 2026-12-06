#!/bin/bash
# ===========================================================================
# install_gcc9_m32_into_devtoolset.sh —— 把 GCC 9.3.0 构建出的 32 位
#   libstdc++ 产物补进 devtoolset-9 的 <triplet>/9/32/，替换原有断链，
#   使 devtoolset 的 g++-9 恢复真正的 i686 编译+链接能力。
#
# 实测（centos7）：修复后 g++-9 -m32 -std=c++14 编译/链接/运行 + -static-libstdc++
# 全部通过，且 36 个 stdref 全部可编译、矩阵组 centos7-gcc32-O2 = 274 PASS/0 FAIL/0 SKIP。
#
 sudo -S bash install_gcc9_m32_into_devtoolset.sh| sudo -S bash install_gcc9_m32_into_devtoolset.sh
#       （sudo 口令按本机；centos6/7 均为 123）
# ===========================================================================
set -u
PREFIX="${PREFIX:-/opt/gcc9m32}"

# devtoolset-9 的 32 位库目录（EL6/EL7 都是 x86_64-redhat-linux/<ver>/32）
D="$(ls -d /opt/rh/devtoolset-9/root/usr/lib/gcc/x86_64-redhat-linux/*/32 2>/dev/null | head -1)"
if [ -z "$D" ] || [ ! -d "$D" ]; then
  echo "FATAL: 找不到 devtoolset-9 的 32 位库目录；请检查："
  ls -d /opt/rh/devtoolset-9/root/usr/lib/gcc/*/*/ 2>/dev/null
  exit 1
fi
echo "[install] target dir: $D"
echo "[install] 修复前（应看到指向 i686-redhat-linux/9/ 的断链 + RHEL GROUP 脚本 libstdc++.so）："
ls -la "$D" | grep -i stdc

# 1) 校验源产物是 32 位
if ! file "$PREFIX/lib/libstdc++.so.6" | grep -q "ELF 32-bit"; then
  echo "FATAL: $PREFIX/lib/libstdc++.so.6 不是 32 位 ELF（prefix/构建不对）"; exit 1
fi

# 2) 替换断链 + 把 RHEL GROUP 脚本 libstdc++.so 换成直连 .so.6
sudo rm -f "$D/libstdc++.a" "$D/libstdc++fs.a" "$D/libstdc++_nonshared.a" \
           "$D/libstdc++.so" "$D/libstdc++.so.6"
sudo cp -f "$PREFIX/lib/libstdc++.a" "$PREFIX/lib/libstdc++fs.a" "$D"/
sudo cp -f "$PREFIX/lib/libstdc++.so.6.0.28" "$D"/
sudo ln -sf libstdc++.so.6.0.28 "$D/libstdc++.so.6"
sudo ln -sf libstdc++.so.6 "$D/libstdc++.so"

echo "[install] 修复后："
ls -la "$D" | grep -i stdc

# 3) 验证
cat > /tmp/gcc9m32_probe.cpp <<'CPP'
#include <memory>
#include <stdexcept>
#include <string>
int main()
{
  std::unique_ptr<int> p(new int(3));
  std::string s = "ok";
  try { throw std::runtime_error("x"); }
  catch (const std::exception &e) { if (e.what()[0] != 'x') return 1; }
  return (*p == 3 && s == "ok") ? 0 : 1;
}
CPP
echo "[install] 动态链接验证:"
/usr/local/bin/g++-9 -m32 -std=c++14 /tmp/gcc9m32_probe.cpp -o /tmp/gcc9m32_probe_dyn 2>&1 | tail -3
file /tmp/gcc9m32_probe_dyn | cut -c1-80
echo -n "  动态（需 LD_LIBRARY_PATH=$PREFIX/lib）: "
LD_LIBRARY_PATH="$PREFIX/lib" /tmp/gcc9m32_probe_dyn && echo "RUN-OK" || echo "RUN-FAIL"
echo "[install] 静态 libstdc++ 验证（矩阵实际口径）:"
/usr/local/bin/g++-9 -m32 -std=c++14 -static-libstdc++ /tmp/gcc9m32_probe.cpp -o /tmp/gcc9m32_probe_st 2>&1 | tail -3
file /tmp/gcc9m32_probe_st | cut -c1-80
echo -n "  静态: "; /tmp/gcc9m32_probe_st && echo "RUN-OK" || echo "RUN-FAIL"
echo "[install] DONE"
