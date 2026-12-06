#!/bin/bash
# ===========================================================================
# build_gcc9_m32.sh —— 在 EL6/EL7（centos6/7）上构建 GCC 9.3.0 的 **32 位**
#                      libgcc + libstdc++，用于补齐 devtoolset-9 缺失的 i686 侧
#
# 背景：devtoolset-9 只装 x86_64；其 9/32/libstdc++.a 是指向不存在的
#       i686-redhat-linux/9/ 的断链 → g++-9 -m32 只能编译、不能链接。
# 做法：源码构建上游 GCC 9.3.0 的 target libgcc/libstdc++（--enable-multilib 后
#       32 位 libstdc++ 装到 <prefix>/lib/，64 位在 <prefix>/lib64/），
#       再把 32 位产物补进 devtoolset-9 的 9/32/（见 install_gcc9_m32_into_devtoolset.sh）。
#
# 用法:  bash build_gcc9_m32.sh            # 需要 sudo（装到 /opt/gcc9m32）
#        JOBS=4 bash build_gcc9_m32.sh
#
# 前置（centos6 实测确认）:
#   - glibc-devel.i686 已装（提供 32 位 glibc 头/crt）；rpm -q glibc-devel.i686
#   - /usr/local/bin/g++-9 或 /opt/rh/devtoolset-9/root/usr/bin/g++ 存在
#     （EL6 系统 g++ 4.4.7 不是 C++11 编译器，不能构建 GCC 9，必须用 devtoolset
#      的 g++ 作 host C++ 编译器；EL7 系统 g++4.8.5 可直接用作 host）
#   - gmp/mpfr/mpc 源码包（GCC 9 要求 GMP>=4.3.2/MPFR>=2.4.2/MPC>=0.8.1；
#     EL6 系统包过旧，必须用 in-tree 新版）。已有下载时本脚本自动解压并软链，
#     不需要 isl（configure 加 --without-isl）。
#
# 实测（centos7，4 核）：下载≈1min + configure 15s + make 3m45s（--disable-bootstrap）
# ===========================================================================
set -u
PREFIX="${PREFIX:-/opt/gcc9m32}"
SRC="${SRC:-/opt/gcc9build}"
JOBS="${JOBS:-4}"
GCC_VER="${GCC_VER:-9.3.0}"

mkdir -p "$SRC" || exit 1
sudo mkdir -p "$SRC" "$PREFIX" 2>/dev/null || true
sudo chown -R "$(id -u):$(id -g)" "$SRC" 2>/dev/null || true
cd "$SRC" || exit 1

# 1) 源码
if [ ! -f "gcc-$GCC_VER.tar.xz" ]; then
  echo "[gcc9m32] download gcc-$GCC_VER.tar.xz"
  curl -fL --retry 3 -o "gcc-$GCC_VER.tar.xz" \
    "https://mirrors.aliyun.com/gnu/gcc/gcc-$GCC_VER/gcc-$GCC_VER.tar.xz" || exit 1
fi
[ -d "gcc-$GCC_VER" ] || tar xf "gcc-$GCC_VER.tar.xz" || exit 1
cd "gcc-$GCC_VER" || exit 1

# 2) in-tree 依赖库（gmp/mpfr/mpc 必须放在源码树根，名字固定为 gmp/mpfr/mpc）
for lib in gmp mpfr mpc; do
  if [ ! -e "$lib" ]; then
    tb="$(ls ${lib}-*.tar.* 2>/dev/null | head -1)"
    if [ -n "$tb" ]; then
      tar xf "$tb" || exit 1
      d="$(basename "$tb")"; d="${d%.tar.*}"
      ln -sfn "$d" "$lib"
      echo "[gcc9m32] in-tree $lib -> $d"
    else
      echo "[gcc9m32] WARN: 未找到 $lib-*.tar.*（陈 EL6 系统库过旧时会 configure 失败）"
    fi
  fi
done

# 3) host 编译器：EL6 必须 devtoolset-9 的 gcc/g++（系统 4.4.7 非 C++11）
if [ -x /opt/rh/devtoolset-9/root/usr/bin/g++ ]; then
  export CC=/opt/rh/devtoolset-9/root/usr/bin/gcc
  export CXX=/opt/rh/devtoolset-9/root/usr/bin/g++
elif [ -x /usr/local/bin/g++-9 ]; then
  export CC="$(dirname /usr/local/bin/g++)/gcc"
  export CXX=/usr/local/bin/g++-9
  [ -x "$CC" ] || unset CC
fi
echo "[gcc9m32] host CC=${CC:-default} CXX=${CXX:-default}"

# 4) 配置 + 只构建 target libgcc/libstdc++（会先建 stage1 all-gcc）
rm -rf build && mkdir build && cd build || exit 1
../configure --prefix="$PREFIX" --enable-languages=c,c++ --disable-bootstrap \
  --enable-multilib --without-isl \
  --disable-libsanitizer --disable-libssp --disable-libquadmath \
  --disable-libgomp --disable-libatomic --disable-libvtv --disable-libmpx \
  --disable-libstdcxx-pch --disable-werror || { echo "[gcc9m32] CONFIGURE-FAIL"; exit 1; }
echo "[gcc9m32] configure OK; make -j$JOBS all-target-libgcc all-target-libstdc++-v3"
make -j"$JOBS" all-target-libgcc all-target-libstdc++-v3 || { echo "[gcc9m32] MAKE-FAIL"; exit 1; }
sudo make install-target-libgcc install-target-libstdc++-v3 || { echo "[gcc9m32] INSTALL-FAIL"; exit 1; }

echo "[gcc9m32] BUILD-OK"
echo "--- 32 位产物（multilib 的 32 位在 <prefix>/lib/，64 位在 <prefix>/lib64/）---"
ls -la "$PREFIX/lib"/libstdc++* 2>/dev/null | head
file "$PREFIX/lib/libstdc++.so.6" 2>/dev/null
echo "--- 32 位 libgcc/crt（<prefix>/lib/gcc/<triplet>/$GCC_VER/32/）---"
ls "$PREFIX"/lib/gcc/*/"$GCC_VER"/32/ 2>/dev/null | head -5
