# 高铁票务系统（单文件跨平台版）

> High-Speed Rail Ticketing System

本项目参照 `ConsoleApplication1` 压缩包中的单文件工程结构，将原有 `src/` 多文件
实现合并为一个 [src/rail_ticket.cpp](src/rail_ticket.cpp)：

- Windows：使用 Win32 API 构建图形界面（GUI）；
- macOS / Linux：使用同一份源码中的跨平台终端 UI，无额外第三方依赖；
- 业务规则、订单管理、库存、高峰日配置和 CSV 持久化均在单文件中完成；
- 数据文件统一为 `stock.csv`、`orders.csv`、`holidays.csv`。

## 功能

### 旅客端

- 查询票价：查看不同日期类型、座位等级和乘客类型的单程票价；
- 查看余票与自定义高峰日；
- 购票：输入姓名、出生日期、出行日期、座位等级、票种、数量和优待票属性；
- 购票前自动试算并确认，显示乘客类型、日期类型、单价、团体折扣和占用座位；
- 按姓名模糊查询我的订单；
- 按订单号退票并恢复余票。

### 管理端

- 查询票价、查看全部订单、按订单号或姓名查询订单；
- 代客下单、修改订单、删除订单并恢复余票；
- 补充余票、按总价升序排列订单；
- 订单数、票数、销售额、平均票价和分类销量统计；
- 添加/删除自定义高峰日，修改后自动重算已有订单票价。

## 计价规则（参照压缩包）

### 基础票价与日期类型

| 日期类型 | 判定 | 二等座 | 一等座 | 商务座 |
| --- | --- | ---: | ---: | ---: |
| 平日 | 其他日期 | 460.00 | 760.00 | 1420.00 |
| 周末/暑运 | 周六、周日或 7～8 月 | 506.00 | 836.00 | 1562.00 |
| 春运/法定节假日 | 自定义高峰日、5 月 1-5 日、10 月 1-7 日 | 575.00 | 950.00 | 1775.00 |

### 乘客折扣

| 乘客类型 | 条件 | 折扣 |
| --- | --- | ---: |
| 儿童票 | 出行当天未满 12 岁 | 5 折 |
| 学生票 | 12～24 岁 | 8 折 |
| 成人票 | 25～59 岁 | 原价 |
| 老年票 | 60 岁及以上 | 7 折 |
| 优待票 | 手动勾选（残疾军人、消防救援人员等） | 5 折 |

### 其他规则

- 往返票：单程折后价 `× 2 × 90%`，每张占用 2 个座位；
- 团体折扣：单次购买 5 张及以上，订单总价再享 95 折；
- 单次最多购买 9 张；
- 自定义高峰日优先于内置日期规则；
- 高峰日变更后自动重算现有订单的日期类型和价格。

## 构建运行

### macOS / Linux

```bash
cmake -S . -B build
cmake --build build --config Release
./build/rail_ticket_app
```

macOS 无法直接使用 Win32 API，因此自动编译同一份源码中的终端 UI。终端 UI 覆盖
旅客端、管理端全部操作，不需要额外安装 Qt、SDL 或 ncurses。

也可以指定数据目录：

```bash
./build/rail_ticket_app ./data
```

### Windows

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\rail_ticket_app.exe
```

Windows 下 CMake 自动生成 Win32 GUI 程序，并链接 `user32`、`gdi32`、`comctl32`。

CMake 构建完成后会把 `data/` 复制到可执行文件旁，Windows GUI 会把工作目录切换到
可执行文件所在目录，因此直接双击运行即可读取同目录的数据文件。

## 自动测试

```bash
ctest --test-dir build -C Release --output-on-failure
```

也可以直接运行：

```bash
./build/rail_ticket_tests
./build/rail_ticket_tests --check-data data
```

当前测试包含 10 组核心测试：

- 日期合法性、闰年、日期解析、年龄；
- 日期类型（平日/周末暑运/节假日/自定义高峰日）；
- 基础票价、乘客年龄边界、折扣、往返票、团体折扣；
- 库存扣减、恢复、补充和上限；
- 创建订单、修改订单、退票、库存回滚、持久化和订单号延续；
- 余票不足拦截；
- 高峰日新增/删除后的订单重算；
- CSV 转义、UTF-8 BOM、坏行跳过和往返加载；
- 统计与按总价排序；
- 仓库样例数据校验。

## 数据文件

`data/stock.csv`：

```csv
seat_class,available
second,100
first,100
business,100
```

`data/orders.csv`：

```csv
id,passenger_name,birth_date,travel_date,seat_class,passenger_type,ticket_type,quantity,seats_used,day_type,unit_price,total_price
```

`data/holidays.csv`：

```csv
date
2025-01-28
2025-01-29
```

保存时写入 UTF-8 BOM；加载时兼容 BOM、CRLF、空行、`#` 注释、带引号 CSV 字段和
`YYYY-MM-DD` / `YYYYMMDD` 日期格式。订单、库存和高峰日均采用“内存事务 + 写盘
失败回滚”的处理方式。

## 项目结构

```text
.
├── CMakeLists.txt
├── README.md
├── data/
│   ├── stock.csv
│   ├── orders.csv
│   ├── holidays.csv
│   └── README.txt
├── docs/
│   ├── 功能说明.md
│   ├── 需求实现对照.md
│   ├── 测试用例.md
│   ├── 开发日志.md
│   └── AI使用说明.md
├── src/
│   └── rail_ticket.cpp
├── tests/
│   └── TestRail.cpp
└── Legacy/                  # 历史版本存档，不参与构建
```

`src/rail_ticket.cpp` 在测试时可定义 `RAIL_TICKET_NO_UI`，从而只编译业务核心；
`tests/TestRail.cpp` 直接包含该单文件并运行测试，无需额外的公共头文件。
