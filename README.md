# QtSQL 医院诊疗信息管理系统

本工程用于完成“QtSQL 数据库模块与 View-Model 结构的使用”实验。项目使用 Qt 6 Widgets、Qt SQL 和 SQLite，提供登录、页面切换、患者查询、新增、修改、删除、输入校验、操作记录以及医生和科室数据展示。

## 在 Qt Creator 中打开

1. 打开 `CMakeLists.txt`，选择 `Qt 6.11.2 MinGW 64-bit` Kit。
2. 点击“配置项目”，完成 CMake 配置后构建并运行。
3. 默认登录账户为 `admin`，密码为 `123456`。
4. 数据库文件会在可执行文件同级 `data/clinic.db` 中自动创建并写入初始数据。

## 自动验证

在可执行文件目录运行：

```powershell
.\QtSQLHospital.exe --self-test
```

程序会把结果写入 `data/self_test_results.txt`。测试覆盖正确和错误登录、患者新增、重复身份证拒绝、修改后读取、删除后无残留及数据库连接。

生成报告用界面截图：

```powershell
.\QtSQLHospital.exe --screenshots "D:\Program Files\codex\outputs\实验四截图"
```

## 目录说明

- `src/`：应用源代码。
- `database/schema.sql`：数据库结构与索引定义。
- `assets/`：界面样式和 Qt 资源。
- `build_debug/`：本机 MinGW 构建目录，不属于源代码。

