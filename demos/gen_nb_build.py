#!/usr/bin/env python3
"""从 demos.ipynb 提取所有 code cell，生成 nb_build.py 验证脚本。
用法：python3 demos/gen_nb_build.py
"""
import json, re
from pathlib import Path

NOTEBOOK = Path(__file__).parent.parent / "demos.ipynb"
OUTPUT = Path(__file__).parent / "nb_build.py"

nb = json.loads(NOTEBOOK.read_text())
cells = nb["cells"]

features = []
for cell in cells:
    if cell["cell_type"] != "code":
        continue
    src = "".join(cell["source"])
    # 跳过 setup cell（定义 cpp 函数的那个）
    if "def cpp(" in src:
        continue
    # 解析 cpp(r'''...''', std='c++XX') 调用
    m = re.match(
        r"cpp\(r'''(.+?)'''\s*,\s*std='(c\+\+\d+)'(?:\s*,\s*pthread=True)?\s*\)",
        src, re.DOTALL
    )
    if not m:
        continue
    cpp_src = m.group(1)
    std = m.group(2)
    pthread = "pthread=True" in src
    # 从注释或 markdown 提取标签 — 用源码第一行有效注释
    first_line = cpp_src.strip().split("\n")[0].strip()
    label = first_line if first_line.startswith("//") else ""
    features.append((std, pthread, cpp_src, label))

# 生成脚本
lines = []
lines.append('#!/usr/bin/env python3')
lines.append('# 验证脚本：从 demos.ipynb 自动生成，共 {} 个特性片段'.format(len(features)))
lines.append('# 用法：python3 demos/nb_build.py')
lines.append('import subprocess, shutil')
lines.append('from pathlib import Path')
lines.append('')
lines.append("CXX = 'g++-13' if shutil.which('g++-13') else 'g++'")
lines.append("TMP = Path('/tmp/nb_feat')")
lines.append('')
lines.append('def cpp(src, std, pthread=False, timeout=10, label=""):')
lines.append('    """编译运行内联 C++ 片段，打印输出，返回是否成功。"""')
lines.append('    TMP.mkdir(exist_ok=True)')
lines.append('    srcf = TMP / "src.cpp"')
lines.append('    outf = TMP / "out"')
lines.append('    srcf.write_text(src)')
lines.append('    cmd = [CXX, f"-std={std}", "-O0"]')
lines.append('    if pthread: cmd.append("-pthread")')
lines.append('    cmd += [str(srcf), "-o", str(outf)]')
lines.append('    c = subprocess.run(cmd, capture_output=True, text=True, stdin=subprocess.DEVNULL)')
lines.append('    if c.returncode != 0:')
lines.append("        print(f'  ❌ [{label}] 编译失败:\\n{c.stderr}')")
lines.append('        return False')
lines.append('    try:')
lines.append('        r = subprocess.run([str(outf)], capture_output=True, text=True,')
lines.append('                           timeout=timeout, stdin=subprocess.DEVNULL)')
lines.append('        out = r.stdout + (r.stderr if r.stderr else "")')
lines.append("        print(f'  ✅ [{label}]')")
lines.append("        for line in out.rstrip().splitlines(): print('     ', line)")
lines.append('        return r.returncode == 0')
lines.append('    except subprocess.TimeoutExpired:')
lines.append("        print(f'  ⚠ [{label}] 超时')")
lines.append('        return False')
lines.append('')
lines.append('# ── 特性清单 ──')
lines.append('FEATURES = []')

for std, pthread, cpp_src, label in features:
    # 用 repr 安全嵌入源码，避免引号冲突
    lines.append('')
    lines.append(f'FEATURES.append(({repr(label)}, {repr(std)}, {pthread},')
    lines.append(f'    {repr(cpp_src.rstrip())}))')

lines.append('')
lines.append('# ── 运行 ──')
lines.append('if __name__ == "__main__":')
lines.append(f'    print(f"编译器: {{CXX}}, 共 {{len(FEATURES)}} 个特性片段\\n")')
lines.append('    ok = fail = 0')
lines.append('    for label, std, pthread, src in FEATURES:')
lines.append('        if cpp(src, std, pthread, label=label): ok += 1')
lines.append('        else: fail += 1')
lines.append("    print(f'\\n{\"=\"*40}\\n总结果: 通过 {ok} / 失败 {fail}\\n{\"=\"*40}')")
lines.append('    exit(1 if fail else 0)')

OUTPUT.write_text("\n".join(lines) + "\n")
print(f"生成 {OUTPUT}，共 {len(features)} 个特性片段")
