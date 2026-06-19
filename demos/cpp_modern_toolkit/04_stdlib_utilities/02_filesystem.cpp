// ─────────────────────────────────────────────────────────────
// 主题: 标准库 · std::filesystem
// 章节: 演化文档 C++17 filesystem
// 标准: C++17（用 C++20 编译以便用 ranges 对照）
// 单独编译: g++-13 -std=c++20 02_filesystem.cpp -o t && ./t
// 演示: 跨平台文件系统操作——目录遍历、属性查询、创建/删除、路径拼接。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <filesystem>
#include <vector>
#include <fstream>

namespace fs = std::filesystem;

int main() {
    // 在 build 同级建临时演示目录，运行后清理
    fs::path base = fs::current_path() / "fs_demo_tmp";
    fs::remove_all(base);
    fs::create_directories(base);

    std::cout << "=== 1) 创建目录结构 ===\n";
    fs::create_directories(base / "sub1" / "deep");
    fs::create_directories(base / "sub2");
    std::cout << "  建目录: " << base.relative_path() << "\n";

    std::cout << "\n=== 2) 创建文件并写入 ===\n";
    std::ofstream(base / "a.txt") << "hello filesystem";
    std::ofstream(base / "sub1" / "b.txt") << "nested file";
    std::ofstream(base / "sub1" / "deep" / "c.txt") << "deep file";
    std::ofstream(base / "data.bin") << "binary";
    std::cout << "  创建了 4 个文件\n";

    std::cout << "\n=== 3) 目录遍历 directory_iterator ===\n";
    std::cout << "  顶层内容:\n";
    for (const auto& e : fs::directory_iterator(base)) {
        std::cout << "    " << e.path().filename().string()
                  << (e.is_directory() ? "  [dir]" : "  [file]") << "\n";
    }

    std::cout << "\n=== 4) 递归遍历 recursive_directory_iterator ===\n";
    std::cout << "  全部内容（递归）:\n";
    for (const auto& e : fs::recursive_directory_iterator(base)) {
        std::cout << "    " << fs::relative(e.path(), base).string()
                  << (e.is_directory() ? "/" : "") << "\n";
    }

    std::cout << "\n=== 5) 文件属性查询 ===\n";
    auto f = base / "a.txt";
    std::cout << "  exists:    " << fs::exists(f) << "\n";
    std::cout << "  file_size: " << fs::file_size(f) << " 字节\n";
    std::cout << "  is_regular: " << fs::is_regular_file(f) << "\n";
    std::cout << "  is_dir:    " << fs::is_directory(base) << "\n";

    std::cout << "\n=== 6) 路径操作与拼接 ===\n";
    fs::path p = base / "sub1" / "deep" / "c.txt";
    std::cout << "  完整: " << p.string() << "\n";
    std::cout << "  parent_path: " << p.parent_path().string() << "\n";
    std::cout << "  filename: " << p.filename().string() << "\n";
    std::cout << "  stem: " << p.stem().string() << "\n";      // 去扩展名
    std::cout << "  extension: " << p.extension().string() << "\n";

    std::cout << "\n=== 7) 复制与重命名 ===\n";
    fs::copy(base / "a.txt", base / "a_copy.txt");
    std::cout << "  复制 a.txt → a_copy.txt: " << fs::exists(base / "a_copy.txt") << "\n";
    fs::rename(base / "a_copy.txt", base / "renamed.txt");
    std::cout << "  重命名 → renamed.txt: " << fs::exists(base / "renamed.txt") << "\n";

    std::cout << "\n=== 8) 删除文件/目录 ===\n";
    fs::remove(base / "data.bin");
    std::cout << "  删除 data.bin 后存在: " << fs::exists(base / "data.bin") << "\n";
    fs::remove_all(base / "sub2");
    std::cout << "  remove_all sub2 后存在: " << fs::exists(base / "sub2") << "\n";

    std::cout << "\n=== 9) 统计：递归统计文件数与总大小 ===\n";
    std::uintmax_t total_size = 0;
    int file_count = 0;
    for (const auto& e : fs::recursive_directory_iterator(base)) {
        if (e.is_regular_file()) {
            ++file_count;
            total_size += e.file_size();
        }
    }
    std::cout << "  文件数: " << file_count << "  总大小: " << total_size << " 字节\n";

    // 清理演示目录
    fs::remove_all(base);
    std::cout << "\n  已清理演示目录\n";

    std::cout << "\n结论：filesystem 提供跨平台文件操作，告别手写 opendir/FindFirstFile；\n"
              << "      path 类、递归遍历、属性查询一体化，是文件处理的标准工具。\n";
    return 0;
}
