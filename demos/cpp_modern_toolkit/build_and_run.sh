#!/bin/bash
# ─────────────────────────────────────────────────────────────
# 一键构建并运行「现代 C++ 工具箱」全部 demo
# 用法: cd demos/cpp_modern_toolkit && ./build_and_run.sh
# ─────────────────────────────────────────────────────────────
set -e
cd "$(dirname "$0")"

echo "============ [1/3] cmake 配置 ============"
cmake -B build -S .

echo ""
echo "============ [2/3] 编译全部 demo ============"
cmake --build build -j"$(nproc)"

echo ""
echo "============ [3/3] 顺序运行全部 demo ============"
PASS=0
FAIL=0
while IFS= read -r exe; do
    name="$(basename "$exe")"
    echo ""
    echo "──────── 运行: $name ────────"
    if "$exe"; then
        echo "[OK] $name 退出码 0"
        PASS=$((PASS+1))
    else
        echo "[FAIL] $name 退出码 $?"
        FAIL=$((FAIL+1))
    fi
done < <(find build -type f -executable \
            -not -path "*/CMakeFiles/*" -not -name "a.out" | sort)

echo ""
echo "=========================================="
echo "  结果: 通过 $PASS / 失败 $FAIL"
echo "=========================================="
[ "$FAIL" -eq 0 ]
