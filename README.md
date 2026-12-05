# 学生成绩信息管理系统

![Build and test](https://github.com/madohhh/cpp/actions/workflows/cmake.yml/badge.svg)

2026 年 C++ 期末课程设计项目。项目选择**学生成绩管理**作为应用场景，使用自写
单链表组织核心数据，通过 CSV 文件完成数据加载和保存，并提供键盘交互式菜单。

## 功能

- 用户启动时选择数据文件，也可以运行中切换或创建新的 CSV 文件。
- 查看全部学生，按学号精确查询，按姓名或班级模糊查询。
- 新增、修改、删除学生，并对空字段、重复学号和非法成绩给出提示。
- 按学号、姓名或平均分排序。
- 统计总人数、最高/最低平均分、各课程平均分、通过人数和通过率。
- 特色功能：按平均分排名并生成一、二、三等奖学金候选人名单。
- 每次增删改和排序后自动保存，退出前再次保存。
- CTest 自动测试核心链表、查询、增删改、排序、统计和 CSV 读写。

## 环境要求

- CMake 3.16 或更高版本
- 支持 C++17 的编译器，如 GCC、Clang 或 MSVC
- 不需要第三方库

## 编译与运行

```bash
cmake -S . -B build
cmake --build build --config Release
./build/main_app data/sample_students.csv
```

Windows 多配置生成器的输出路径通常带有配置名：

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\main_app.exe .\data\sample_students.csv
```

直接运行且不传参数时，程序会要求输入数据文件路径。直接回车使用
`data/sample_students.csv`。

检查数据文件格式：

```bash
./build/main_app --check data/sample_students.csv
```

## 操作菜单

```text
1. 加载或切换数据文件
2. 查看全部学生
3. 查询学生
4. 新增学生
5. 修改学生
6. 删除学生
7. 排序
8. 成绩统计
9. 奖学金推荐（特色功能）
0. 保存并退出
```

输入错误会提示重新输入；查询不到数据时显示“未找到”或“暂无学生记录”等明确提示。

## 测试

```bash
ctest --test-dir build -C Release --output-on-failure
```

测试用例和详细设计见：

- [测试用例表](docs/测试用例.md)
- [设计报告](docs/设计报告.md)
- [开发日志](docs/开发日志.md)
- [小组分工与贡献表](docs/分工与贡献表.md)
- [AI 使用说明](docs/AI使用说明.md)

## 样例数据

默认样例文件为 [`data/sample_students.csv`](data/sample_students.csv)，采用 UTF-8
编码，字段顺序如下：

```csv
id,name,class_name,programming,mathematics,english
2026001,张晨,计算机2601,92,88,90
```

| 字段 | 含义 | 规则 |
| --- | --- | --- |
| `id` | 学号 | 非空、全文件唯一，建议使用字符串保存前导零 |
| `name` | 姓名 | 非空，不能包含英文逗号 |
| `class_name` | 班级 | 非空，不能包含英文逗号 |
| `programming` | 程序设计成绩 | 0 到 100 的数字 |
| `mathematics` | 高等数学成绩 | 0 到 100 的数字 |
| `english` | 大学英语成绩 | 0 到 100 的数字 |

空行和以 `#` 开头的行会被忽略。任意数据行格式错误时，整个文件拒绝加载，当前内存
数据保持不变。

## 目录结构

```text
.
├── .github/workflows/cmake.yml
├── CMakeLists.txt
├── data/
│   └── sample_students.csv
├── docs/
│   ├── AI使用说明.md
│   ├── 分工与贡献表.md
│   ├── 开发日志.md
│   ├── 测试用例.md
│   └── 设计报告.md
├── include/
│   ├── linked_list.hpp
│   ├── student.hpp
│   └── student_manager.hpp
├── src/
│   ├── app.cpp
│   ├── main.cpp
│   └── student_manager.cpp
└── tests/
    └── test_core.cpp
```

`src/main.cpp` 是项目初始化时保留的原始入门文件，本课程设计程序入口为
`src/app.cpp`。

## 小组成员与分工

> 成员姓名、学号和实际分工必须由项目组根据真实贡献补充，不能用自动生成内容代替。

| 成员 | 学号 | 主要负责 | 个人讲解视频 |
| --- | --- | --- | --- |
| 待补充 | 待补充 | 待补充 | 待补充 |

## 开发过程说明

仓库要求至少 3 个阶段里程碑、不同日期的多次个人提交和个人讲解视频。这些过程性
材料必须来自真实开发历史，本次代码整理不能追溯或伪造过去的提交日期与成员贡献。
提交最终版本前，请核对仓库 tag、每位成员的提交记录和视频文件。
