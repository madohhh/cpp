# 火车票自助售票系统

> Train Ticket Self-Service System

当前版本对应 M2.5。项目由游乐园票务项目改造而来，保留原有
`include/`、`src/`、`tests/`、`data/` 分层框架、自定义单链表和 CSV
持久化方式，统一改为火车票查询、购票、订单、余票与统计功能。

## 功能概览

- 乘客按座位等级查询基础票价：二等座 500 元、一等座 800 元、商务座 1500 元。
- 乘客输入出生日期后，系统按当前日期计算年龄：
  - `< 14` 岁：儿童票，5 折；
  - `14 ~ 25` 岁：学生票，7.5 折；
  - `> 25` 岁：成人票，原价。
- 乘客选择日期类型：
  - `1` 平日：原价；
  - `2` 春运/法定节假日：基础票价上浮 20%。
- 乘客选择单程票或往返票：
  - 单程票：按折后单程价购买；
  - 往返票：单程折后价 `× 2 × 95%`。
- 支持一次购买 1～9 张车票，输出车票种类、数量、单价和应付金额。
- 程序循环运行，输入 `0` 保存并退出。
- 支持按订单号或姓名查询订单、退票、管理员统计和补充余票。
- 订单使用自写单链表保存，余票和订单使用 UTF-8 CSV 持久化。
- `data/holidays.txt` 支持配置额外节假日，用于“按日期查询日期类型”辅助功能。

## 计价规则

所有金额在内部统一以“分”计算，避免 `0.75`、`0.95` 等浮点折扣产生误差。

```text
基础票价：二等座 500.00 / 一等座 800.00 / 商务座 1500.00
日期倍率：平日 100% / 春运及法定节假日 120%
乘客折扣：儿童 50% / 学生 75% / 成人 100%
单程折后价 = 基础票价 × 日期倍率 × 乘客折扣
单程票价 = 单程折后价
往返票价 = 单程折后价 × 2 × 95%
应付金额 = 单张票价 × 数量
```

补充规则：

- 一次最多购买 9 张；
- 往返票每张占用 2 个座位（去程和返程）；
- `data/holidays.txt` 和内置的 5 月 1～5 日、10 月 1～7 日按节假日处理；
- 日期类型在购票时由乘客明确选择，因此周末不自动上浮。

## 编译运行

```bash
cmake -S . -B build
cmake --build build --config Release
./build/train_app
```

Windows 多配置生成器：

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\train_app.exe
```

CMake 会把 `data/` 复制到可执行文件旁，因此直接运行程序不需要手动指定数据路径。
也可以传入数据目录：

```bash
./build/train_app ./data
```

## 自动测试

```bash
ctest --test-dir build -C Release --output-on-failure
```

也可以单独运行核心测试或校验样例数据：

```bash
./build/train_core_tests
./build/train_app --check data
```

当前自动测试共 32 个用例，覆盖日期、节假日、票价、年龄边界、往返票、数量、
订单号、库存联动、退票、统计、排序和 CSV 往返。

## 数据文件

`data/seat_stock.csv`（仓库样例余票已扣除示例订单占用的座位）：

```csv
seatClass,stock
二等座,299
一等座,178
商务座,60
```

程序未找到余票文件时使用默认余票：二等座 300、一等座 180、商务座 60。

`data/orders.csv`：

```csv
orderId,passengerName,birthDate,age,passengerType,seatClass,dayType,ticketType,quantity,seatsUsed,unitPriceCents,totalCents
T00000001,张晨,19960101,30,成人票,二等座,平日,单程票,1,1,50000,50000
T00000002,李雨桐,20120520,14,学生票,一等座,春运/法定节假日,往返票,1,2,136800,136800
```

`data/holidays.txt` 每行可填写一个 `YYYYMMDD`、`YYYY-MM-DD` 或闭区间，例如：

```text
# 自定义节假日
20260101
20260101-20260103
```

空白行和 `#` 注释会被忽略；非法日期行会跳过并在加载信息中提示。

## 项目结构

```text
.
├── CMakeLists.txt
├── README.md
├── data/
│   ├── orders.csv
│   ├── seat_stock.csv
│   ├── holidays.txt
│   └── README.txt
├── docs/
│   ├── 功能说明.md
│   ├── 需求实现对照.md
│   ├── 测试用例.md
│   ├── 开发日志.md
│   └── AI使用说明.md
├── include/
│   ├── AdminMenu.h
│   ├── App.h
│   ├── CsvStore.h
│   ├── DateUtils.h
│   ├── FareRules.h
│   ├── HolidayCalendar.h
│   ├── OrderManager.h
│   ├── PassengerMenu.h
│   ├── SeatStock.h
│   ├── TextUtils.h
│   ├── Ui.h
│   └── linked_list.hpp
├── src/
│   ├── AdminMenu.cpp
│   ├── App.cpp
│   ├── CsvStore.cpp
│   ├── DateUtils.cpp
│   ├── FareRules.cpp
│   ├── HolidayCalendar.cpp
│   ├── OrderManager.cpp
│   ├── PassengerMenu.cpp
│   ├── SeatStock.cpp
│   ├── TextUtils.cpp
│   ├── Ui.cpp
│   └── main.cpp
├── tests/
│   ├── TestFramework.h
│   ├── TestUtil.h
│   ├── TestDate.cpp
│   ├── TestFare.cpp
│   ├── TestHoliday.cpp
│   ├── TestOrder.cpp
│   ├── TestCsv.cpp
│   └── TestMain.cpp
└── Legacy/                  # 历史版本存档，不参与 CMake 构建
```

## M2.5 清理内容

- 移除旧的游乐园 `park_*` 源码、测试、文档和数据文件；
- 补齐新架构缺失的 `FareRules`、`OrderManager`、`SeatStock`、`CsvStore`、
  `HolidayCalendar`、`DateUtils`、`Ui`、菜单和测试基础设施；
- 修复 `Inventory/SeatStock`、`saveInventory/saveStock` 等命名不一致问题；
- 按最新火车票规则替换旧票价，统一金额为整数分；
- 将 CMake 工程、可执行目标、工作流和样例数据统一为 `train_*`；
- 用 32 个自动测试替代原先分散且无法编译的测试文件。

## 小组成员

| 姓名 | 学号 |
| --- | --- |
| 周籽熹 | 26123642 |
| 郑佳隽 | 26123652 |
| 李子航 | 26123653 |
| 肖正阳 | 26123614 |
