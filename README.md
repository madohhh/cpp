# 游乐园票务信息管理系统

> Amusement Park Ticketing System

当前版本对应 M2。项目在 M1 票种、票价、库存和订单功能基础上，加入从
`legacy2` 提取并完善的可配置节假日功能，继续使用模块化 C++17 实现。

## 当前功能

- 游客查看六种票型的常规日、高峰日、特别高峰日价格与余票。
- 游客按出生日期和入园日期自动获得票种、日期类型和最终票价。
- 游客可按姓名查询订单；同姓名的多张订单使用唯一订单号区分。
- 管理员可查看、查询、新增、修改、删除和按票价排序订单。
- 删除订单自动恢复库存，修改票种时同步调整库存。
- 管理员可补充库存、按票种统计销量和销售总额。
- 从 `data/holidays.txt` 加载自定义节假日，并优先判定为特别高峰日。
- 库存与订单保存为 UTF-8 CSV 文件，退出时自动保存。
- 节假日配置变更后，加载旧订单会自动重算日期类型和票价。
- CTest 自动验证内置/自定义节假日、票价、订单生命周期、库存回滚和文件往返。

## 相对 p1 的主要修正

| p1 问题 | 当前处理 |
| --- | --- |
| `char visitorName[20]` 存在溢出风险且不能保留空格 | 改用 `std::string` |
| 只能按姓名删除，同名订单无法区分 | 增加唯一订单号和按订单号操作 |
| 删除订单不恢复库存 | 删除时归还对应票种库存 |
| 修改票种不调整库存 | 先归还旧票，再扣减新票 |
| 日期仅检查 1～31 日 | 检查大小月、闰年和有效年份 |
| 周末按普通日处理 | 使用日期算法识别周末；周末及暑期为高峰日 |
| 60 岁仍按标准票处理 | 调整为 60 岁及以上购买老年票 |
| 直接读写裸结构体二进制文件 | 改为跨平台、可读的 CSV |
| `cin >>` 错误后菜单可能反复失败 | 菜单输入使用逐行解析和重试 |

日期类型规则：自定义节假日、5 月 1～5 日和 10 月 1～7 日为特别高峰日；周末及
6～8 月为高峰日；其他日期为常规日。自定义节假日文件不存在时自动回退到内置规则。

## 编译运行

```bash
cmake -S . -B build
cmake --build build --config Release
./build/park_app data/stock.csv data/orders.csv data/holidays.txt
```

Windows 多配置生成器：

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\park_app.exe .\data\stock.csv .\data\orders.csv .\data\holidays.txt
```

不传参数时，程序从可执行文件所在目录读取 `data/stock.csv` 和
`data/orders.csv`。CMake 构建后会自动把样例数据复制到可执行文件旁，因此在
Visual Studio 中直接运行或在资源管理器中双击 `park_app.exe` 都不依赖当前工作目录。

程序启动时会自动把 Windows 控制台的输入、输出代码页切换为 UTF-8；macOS 终端默认
使用 UTF-8，不需要额外设置。若仍出现“锟斤拷”等乱码，请确认终端字体支持中文，并
使用 UTF-8 编码保存 CSV 文件。

管理员演示账号默认为：

```text
账号：admin
密码：123456
```

可以通过环境变量 `PARK_ADMIN_USER` 和 `PARK_ADMIN_PASSWORD` 覆盖。该登录方式仅
用于课程演示，不适合真实生产环境。

## 测试

```bash
ctest --test-dir build -C Release --output-on-failure
```

数据检查：

```bash
./build/park_app --check data/stock.csv data/orders.csv data/holidays.txt
```

## 数据文件

库存文件 `data/stock.csv`：

```csv
ticket_type,available
standard,99
child,99
elder,100
disabled,100
infant,100
two_day,100
```

订单文件 `data/orders.csv`：

```csv
id,visitor_name,birth_date,visit_date,ticket_type,day_type,final_price
100001,张晨,1996-01-01,2026-10-02,standard,special_peak,799.00
```

节假日文件 `data/holidays.txt` 每行填写一个 `YYYYMMDD` 或 `YYYY-MM-DD` 日期：

```text
# 每行一个日期
20260101
20260216
20261001
```

空白行和 `#` 注释会被忽略，重复日期自动去重，非法日期会阻止加载并给出提示。

详细字段、模块和规则见 [M2 设计说明](docs/M2_设计说明.md)。

## 仓库结构

```text
.
├── data/
│   ├── orders.csv
│   ├── holidays.txt
│   └── stock.csv
├── docs/
│   ├── AI使用说明.md
│   ├── M1_设计说明.md
│   ├── M2_设计说明.md
│   ├── 分工与贡献表.md
│   ├── 开发日志.md
│   └── 测试用例.md
├── include/
│   ├── linked_list.hpp
│   ├── park.hpp
│   └── park_system.hpp
├── src/
│   ├── main.cpp
│   ├── park.cpp
│   ├── park_system.cpp
│   └── text_utils.hpp
└── tests/
    └── test_park_core.cpp
```

`src/main.cpp` 是唯一程序入口；`src/text_utils.hpp` 集中提供源文件共用的字符串
清理和 CSV 拆分函数。可执行目标为 `park_app`，构建产物旁的 `data/` 是运行时使用的
数据目录。

## 小组成员

| 姓名| 学号 | 分工 |
| ---| --- | --- |
| 周籽熹 | 26123642 | --- |
| 郑佳隽 | 26123652 | --- |
| 李子航 | 26123653 | --- |
| 肖正阳 | 26123614 | --- |

## 后续阶段

- M3：补充设计报告、更多真实测试记录、完整成员分工和最终可执行程序。
