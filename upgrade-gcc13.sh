#!/bin/bash
# 升级 g++ 到 13，支持 C++20/23
# 适用于 Ubuntu 18.04 bionic，使用清华 TUNA PPA 镜像
set -e

GCC_VER=13
GPP="g++-${GCC_VER}"
GCC="gcc-${GCC_VER}"
KEY=60C317803A41BA51845E371A1E9377A2BA9EF27F
SRC_FILE=/etc/apt/sources.list.d/toolchain-ppa.list

echo "=========================================="
echo "  升级 g++ 到 ${GCC_VER} — C++20/23 支持"
echo "  系统: $(lsb_release -ds 2>/dev/null || echo Ubuntu)"
echo "=========================================="

# ── 1. 检查是否已安装 ──
if command -v "${GPP}" &>/dev/null; then
    echo ""
    echo "[SKIP] ${GPP} 已安装: $(${GPP} --version | head -1)"
    echo "如需重装请先: sudo apt remove --purge ${GPP} ${GCC}"
else
    echo ""

    # ── 2. 添加清华 PPA 镜像源 ──
    if [ ! -f "${SRC_FILE}" ]; then
        echo ">>> 添加清华 toolchain PPA 镜像源..."
        echo "deb https://mirrors.tuna.tsinghua.edu.cn/ubuntu-ppa/ubuntu-toolchain-r/test/ubuntu bionic main" \
            | sudo tee "${SRC_FILE}"
    else
        echo "[OK] 源文件已存在: ${SRC_FILE}"
    fi

    # ── 3. 导入 GPG key ──
    echo ""
    echo ">>> 导入 GPG 公钥..."
    # apt-key 在 18.04 可用，忽略 deprecated 警告
    sudo apt-key adv --keyserver hkp://keyserver.ubuntu.com:80 --recv-keys "${KEY}" 2>&1 \
        || echo "⚠ GPG 导入有警告，继续..."

    # ── 4. 更新并安装 ──
    echo ""
    echo ">>> apt update..."
    sudo apt update

    echo ""
    echo ">>> 安装 ${GPP} ${GCC}..."
    sudo apt install -y "${GPP}" "${GCC}"

    echo ""
    echo "[OK] ${GPP} 安装完成: $(${GPP} --version | head -1)"
fi

# ── 5. 设置 update-alternatives ──
echo ""
echo ">>> 注册为默认编译器 (priority=130)..."
sudo update-alternatives --install /usr/bin/g++ g++ /usr/bin/"${GPP}" 130 2>/dev/null || true
sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/"${GCC}" 130 2>/dev/null || true

# ── 6. 验证 ──
echo ""
echo "=========================================="
echo "  验证"
echo "=========================================="
echo ""

echo "--- g++ 版本 ---"
g++ --version | head -2

echo ""
echo "--- C++ 标准支持 ---"

test_std() {
    local std=$1
    printf "  %-8s : " "${std}"
    if echo "int main(){}" | g++ -std="${std}" -x c++ - -o /dev/null 2>/dev/null; then
        echo "✅ OK"
    else
        echo "❌ 不支持"
    fi
}

test_std c++11
test_std c++14
test_std c++17
test_std c++20
test_std c++23

echo ""
echo "--- Concepts 测试 (C++20 核心特性) ---"
cat > /tmp/concepts_test.cpp << 'EOF'
#include <concepts>
template<class T> requires std::integral<T>
T twice(T x) { return x * 2; }
int main() {
    static_assert(twice(21) == 42);
    // twice(3.14);  // 这行放开会编译报错，说明 concept 生效
    return 0;
}
EOF
if g++ -std=c++20 /tmp/concepts_test.cpp -o /tmp/concepts_test 2>/dev/null; then
    echo "  Concepts     : ✅ OK"
    rm -f /tmp/concepts_test /tmp/concepts_test.cpp
else
    echo "  Concepts     : ❌ 失败"
fi

echo ""
echo "--- Ranges 测试 (C++20 核心特性) ---"
cat > /tmp/ranges_test.cpp << 'EOF'
#include <vector>
#include <ranges>
#include <iostream>
int main() {
    auto v = std::vector{1,2,3,4,5};
    auto even = v | std::views::filter([](int x){ return x%2==0; });
    int sum = 0;
    for (int x : even) sum += x;
    return (sum == 6) ? 0 : 1;
}
EOF
if g++ -std=c++20 /tmp/ranges_test.cpp -o /tmp/ranges_test 2>/dev/null; then
    echo "  Ranges       : ✅ OK"
    rm -f /tmp/ranges_test /tmp/ranges_test.cpp
else
    echo "  Ranges       : ❌ 失败"
fi

echo ""
echo "=========================================="
echo "  完成！"
echo "  当前默认 g++: $(which g++)"
echo "  版本: $(g++ --version | head -1)"
echo "=========================================="
