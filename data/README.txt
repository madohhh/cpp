程序运行时会在此目录使用以下 CSV 文件：
  stock.csv     余票存量（seat_class,available）
  orders.csv    订单数据（12 个字段）
  holidays.csv  自定义高峰日（date，一行一个）
  timetable.csv 列车时刻表（Windows GUI 展示）
  ui_settings.ini 界面设置（font_size，默认 19，可选 14～26）

默认余票：second 100、first 100、business 100。
删除这三个文件后重新启动，程序会提示是否初始化默认数据。
