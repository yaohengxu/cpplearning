#!/bin/bash
# ─────────────────────────────────────────────────────────────
# 顶层一键构建并运行「所有 demo 包」的全部 demo
# 用法: cd demos && ./build_and_run_all.sh
# ─────────────────────────────────────────────────────────────
set -e
cd "$(dirname "$0")"

echo "============ [1/3] cmake 配置（所有包）============"
cmake -B build -S .

echo ""
echo "============ [2/3] 编译全部 demo ============"
cmake --build build -j"$(nproc)"

echo ""
echo "============ [3/3] 顺序运行全部 demo ============"
PASS=0
FAIL=0
while IFS= read -r exe; do
    # 显示包名/子目录/文件名，便于定位
    rel="${exe#build/}"
    echo ""
    echo "──────── 运行: $rel ────────"
    if "$exe"; then
        echo "[OK] $rel"
        PASS=$((PASS+1))
    else
        echo "[FAIL] $rel 退出码 $?"
        FAIL=$((FAIL+1))
    fi
done < <(find build -type f -executable \
            -not -path "*/CMakeFiles/*" -not -name "a.out" | sort)

echo ""
echo "=========================================="
echo "  总结果: 通过 $PASS / 失败 $FAIL"
echo "=========================================="
[ "$FAIL" -eq 0 ]
