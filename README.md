# student-grades-c

一个用 C 写的小型学生成绩管理系统，控制台程序。数据保存在同目录的 students.csv，支持命令行和交互菜单两种用法。

这个项目不大，主要是把链表、文件读写、qsort 和命令行参数放在一起练一遍。

## 功能

- 添加学生：学号、姓名、班级、数学、英语、C 语言成绩
- 按学号删除、修改成绩
- 按学号 / 姓名 / 班级关键字搜索
- 列出全部学生，显示总分和平均分
- 按 id / name / total / average / math / english / c 排序
- 统计：各科平均分、及格率、最高/最低总分、全科及格人数
- 启动时读取 students.csv，修改后自动保存
- 不带参数时进入交互菜单

## 编译

需要 gcc / MinGW：

```bash
make
```

Windows 下生成 `grades.exe`，Linux/macOS 下生成 `grades`。

手动编译：

```bash
gcc -std=c11 -O2 -o grades src/main.c
# Windows
gcc -std=c11 -O2 -o grades.exe src/main.c
```

## 使用

```bash
# 添加
./grades add 2024001 Alice CS 90 85 88

# 查询、统计
./grades list
./grades search 2024
./grades stats

# 修改、排序、删除
./grades update 2024001 95 90 92
./grades sort total
./grades delete 2024002

# 保存（add/update/delete 会自动保存，这个命令也可以手动保存一次）
./grades save
```

Windows 下是 `grades.exe`。

不带参数运行：

```bash
./grades
```

会打开菜单：

```
1. 添加学生
2. 删除学生
3. 修改成绩
4. 搜索
5. 列出全部
6. 排序
7. 统计
8. 保存
0. 退出
```

## 数据文件

程序启动时会读当前目录的 `students.csv`，修改后写回。文件格式：

```
id,name,class,math,english,c
2024001,Alice,CS,90.00,85.00,88.00
2024002,Bob,SE,70.00,75.00,80.00
```

姓名和班级里不能有逗号；成绩范围是 0 到 100；学号不能重复。字段用简单的逗号分隔，没有做完整的 CSV 转义。

## 测试

```bash
python tests/test.py
# 或者
make test
```

测试会创建临时目录，覆盖添加、列表、搜索、修改、删除、排序、统计、CSV 读写、重复学号、非法成绩和交互菜单。本机 Windows + MinGW GCC 14.2 + Python 3.12，11 个用例通过。

## 代码结构

只有 `src/main.c` 一个源文件，按函数分块：

- Student 结构体和链表操作：`find_by_id`、`append_node`、`free_students`
- 文件：`load_csv`、`save_csv`
- 业务：`do_add`、`do_delete`、`do_update`、`do_search`、`do_list`、`do_sort`、`do_stats`
- 交互：`menu`、`read_line`
- 命令行：`main` 里按 argv 分发

排序时把链表节点指针拷到数组里，用 `qsort` 排序后输出，不改动数据文件里的顺序。链表从头遍历插入，数据量小所以没有维护尾指针。

## 已知限制

- 单用户、单进程，没有登录和权限
- 数据全在内存里，程序退出前会保存；如果保存失败会打印错误
- CSV 没有处理引号、转义和换行，姓名/班级不能包含逗号
- 只支持 ASCII 学号，姓名支持中文，但控制台要看 Windows 的 UTF-8 输出设置
- 没有数据库和并发控制

## 后面可以做什么

- 换成 SQLite，练习 SQL
- 加 Web 界面，做成一个小后端
- 加大作业类型的多课程成绩、加权平均
- 用哈希表按学号查找

## License

MIT
