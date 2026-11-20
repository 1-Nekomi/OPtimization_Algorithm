# 最优化算法课程设计

- [core/algorithms](core/algorithms) 存放三种 C++ 算法。
- [core/questions](core/questions) 存放十个题目的 C++ 入口。
- [core/tools/src/optbench.cpp](core/tools/src/optbench.cpp) 将各题的 `start()` 绑定到 Python。
- [core/CMakeLists.txt](core/CMakeLists.txt) 定义静态库和 Python 扩展，构建产物位于 `core/build/`。
- [scripts/main.py](scripts/main.py) 依次调用十个题目。

在仓库根目录执行 `uv run scripts/main.py`。uv 会调用 CMake 构建扩展并安装到项目虚拟环境。各题的求解入口仍是占位实现，当前运行会报告 `solver not implemented`。
