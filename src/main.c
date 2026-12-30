#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define DATA_FILE "students.csv"
#define MAX_ID 32
#define MAX_NAME 64
#define MAX_CLASS 64

typedef struct Student {
    char id[MAX_ID];
    char name[MAX_NAME];
    char class_name[MAX_CLASS];
    double math;
    double english;
    double c;
    struct Student *next;
} Student;

static Student *g_head = NULL;
static size_t g_count = 0;
static int g_sort_mode = 0;

enum {
    SORT_ID = 0,
    SORT_NAME,
    SORT_TOTAL,
    SORT_AVERAGE,
    SORT_MATH,
    SORT_ENGLISH,
    SORT_C
};

static double total(const Student *s) {
    return s->math + s->english + s->c;
}

static double average(const Student *s) {
    return total(s) / 3.0;
}

static int valid_score(double v) {
    return v >= 0.0 && v <= 100.0;
}

static int valid_field(const char *s) {
    if (!s || !*s) return 0;
    for (const char *p = s; *p; p++) {
        if (*p == ',' || *p == '\n' || *p == '\r') return 0;
    }
    return 1;
}

static Student *find_by_id(const char *id) {
    for (Student *s = g_head; s; s = s->next) {
        if (strcmp(s->id, id) == 0) return s;
    }
    return NULL;
}

static Student *append_node(const char *id, const char *name, const char *cls,
                            double math, double english, double c) {
    Student *s = (Student *)calloc(1, sizeof(*s));
    if (!s) return NULL;
    snprintf(s->id, sizeof(s->id), "%s", id);
    snprintf(s->name, sizeof(s->name), "%s", name);
    snprintf(s->class_name, sizeof(s->class_name), "%s", cls);
    s->math = math;
    s->english = english;
    s->c = c;

    if (!g_head) {
        g_head = s;
    } else {
        Student *p = g_head;
        while (p->next) p = p->next;
        p->next = s;
    }
    g_count++;
    return s;
}

static void free_students(void) {
    Student *s = g_head;
    while (s) {
        Student *next = s->next;
        free(s);
        s = next;
    }
    g_head = NULL;
    g_count = 0;
}

static void print_student(const Student *s) {
    printf("%-12s %-16s %-16s %6.1f %6.1f %6.1f %8.2f %7.2f\n",
           s->id, s->name, s->class_name,
           s->math, s->english, s->c, total(s), average(s));
}

static void print_header(void) {
    printf("%-12s %-16s %-16s %6s %6s %6s %8s %7s\n",
           "ID", "Name", "Class", "Math", "English", "C", "Total", "Avg");
    printf("------------------------------------------------------------------------------------------\n");
}

static int parse_double(const char *text, double *out) {
    char *end = NULL;
    double v = strtod(text, &end);
    if (end == text || *end != '\0') return 0;
    *out = v;
    return 1;
}

static int load_csv(void) {
    free_students();
    FILE *fp = fopen(DATA_FILE, "r");
    if (!fp) return 0;

    char line[512];
    int first = 1;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        if (first) {
            first = 0;
            if (strncmp(line, "id,", 3) == 0) continue;
        }

        char copy[512];
        snprintf(copy, sizeof(copy), "%s", line);
        char *fields[7];
        int n = 0;
        for (char *p = strtok(copy, ","); p && n < 7; p = strtok(NULL, ",")) {
            fields[n++] = p;
        }
        if (n != 6) {
            fprintf(stderr, "load: skip malformed line\n");
            continue;
        }

        double math, english, c;
        if (!parse_double(fields[3], &math) ||
            !parse_double(fields[4], &english) ||
            !parse_double(fields[5], &c) ||
            !valid_score(math) || !valid_score(english) || !valid_score(c) ||
            !valid_field(fields[0]) || !valid_field(fields[1]) || !valid_field(fields[2]) ||
            strlen(fields[0]) >= MAX_ID || strlen(fields[1]) >= MAX_NAME ||
            strlen(fields[2]) >= MAX_CLASS) {
            fprintf(stderr, "load: skip invalid record\n");
            continue;
        }
        if (find_by_id(fields[0])) {
            fprintf(stderr, "load: duplicate id %s\n", fields[0]);
            continue;
        }
        if (!append_node(fields[0], fields[1], fields[2], math, english, c)) {
            fprintf(stderr, "load: out of memory\n");
            break;
        }
    }
    fclose(fp);
    return 1;
}

static int save_csv(void) {
    FILE *fp = fopen(DATA_FILE, "w");
    if (!fp) {
        fprintf(stderr, "无法写入 %s: %s\n", DATA_FILE, strerror(errno));
        return 0;
    }
    fprintf(fp, "id,name,class,math,english,c\n");
    for (Student *s = g_head; s; s = s->next) {
        fprintf(fp, "%s,%s,%s,%.2f,%.2f,%.2f\n",
                s->id, s->name, s->class_name, s->math, s->english, s->c);
    }
    fclose(fp);
    return 1;
}

static int do_add(const char *id, const char *name, const char *cls,
                  double math, double english, double c) {
    if (!valid_field(id) || !valid_field(name) || !valid_field(cls)) {
        fprintf(stderr, "字段不能为空，也不能包含逗号\n");
        return 0;
    }
    if (strlen(id) >= MAX_ID || strlen(name) >= MAX_NAME || strlen(cls) >= MAX_CLASS) {
        fprintf(stderr, "字段过长\n");
        return 0;
    }
    if (find_by_id(id)) {
        fprintf(stderr, "学号已存在: %s\n", id);
        return 0;
    }
    if (!valid_score(math) || !valid_score(english) || !valid_score(c)) {
        fprintf(stderr, "成绩必须在 0 到 100 之间\n");
        return 0;
    }
    if (!append_node(id, name, cls, math, english, c)) {
        fprintf(stderr, "内存不足\n");
        return 0;
    }
    printf("已添加: %s %s\n", id, name);
    if (!save_csv()) return 0;
    return 1;
}

static int do_delete(const char *id) {
    Student **pp = &g_head;
    while (*pp && strcmp((*pp)->id, id) != 0) pp = &(*pp)->next;
    if (!*pp) {
        fprintf(stderr, "没有这个学号: %s\n", id);
        return 0;
    }
    Student *victim = *pp;
    *pp = victim->next;
    free(victim);
    g_count--;
    printf("已删除: %s\n", id);
    return save_csv();
}

static int do_update(const char *id, double math, double english, double c) {
    Student *s = find_by_id(id);
    if (!s) {
        fprintf(stderr, "没有这个学号: %s\n", id);
        return 0;
    }
    if (!valid_score(math) || !valid_score(english) || !valid_score(c)) {
        fprintf(stderr, "成绩必须在 0 到 100 之间\n");
        return 0;
    }
    s->math = math;
    s->english = english;
    s->c = c;
    printf("已更新: %s\n", id);
    return save_csv();
}

static void do_search(const char *keyword) {
    if (!keyword || !*keyword) {
        printf("请输入关键字\n");
        return;
    }
    int found = 0;
    for (Student *s = g_head; s; s = s->next) {
        if (strstr(s->id, keyword) || strstr(s->name, keyword) ||
            strstr(s->class_name, keyword)) {
            if (!found) print_header();
            print_student(s);
            found++;
        }
    }
    if (!found) printf("没有找到匹配的学生\n");
}

static void do_list(void) {
    if (!g_head) {
        printf("暂无数据\n");
        return;
    }
    print_header();
    for (Student *s = g_head; s; s = s->next) print_student(s);
}

static int parse_sort_mode(const char *text) {
    if (strcmp(text, "id") == 0) return SORT_ID;
    if (strcmp(text, "name") == 0) return SORT_NAME;
    if (strcmp(text, "total") == 0) return SORT_TOTAL;
    if (strcmp(text, "average") == 0) return SORT_AVERAGE;
    if (strcmp(text, "math") == 0) return SORT_MATH;
    if (strcmp(text, "english") == 0) return SORT_ENGLISH;
    if (strcmp(text, "c") == 0) return SORT_C;
    return -1;
}

static int compare_students(const void *pa, const void *pb) {
    const Student *a = *(const Student *const *)pa;
    const Student *b = *(const Student *const *)pb;
    int cmp = 0;
    switch (g_sort_mode) {
        case SORT_ID: cmp = strcmp(a->id, b->id); break;
        case SORT_NAME: cmp = strcmp(a->name, b->name); break;
        case SORT_TOTAL: cmp = (total(a) < total(b)) - (total(a) > total(b)); break;
        case SORT_AVERAGE: cmp = (average(a) < average(b)) - (average(a) > average(b)); break;
        case SORT_MATH: cmp = (a->math < b->math) - (a->math > b->math); break;
        case SORT_ENGLISH: cmp = (a->english < b->english) - (a->english > b->english); break;
        case SORT_C: cmp = (a->c < b->c) - (a->c > b->c); break;
        default: cmp = 0; break;
    }
    if (cmp == 0) cmp = strcmp(a->id, b->id);
    return cmp;
}

static int do_sort(const char *field) {
    int mode = parse_sort_mode(field);
    if (mode < 0) {
        fprintf(stderr, "sort 字段只能是 id/name/total/average/math/english/c\n");
        return 0;
    }
    if (!g_head) {
        printf("暂无数据\n");
        return 1;
    }
    Student **arr = (Student **)malloc(g_count * sizeof(Student *));
    if (!arr) {
        fprintf(stderr, "内存不足\n");
        return 0;
    }
    size_t i = 0;
    for (Student *s = g_head; s; s = s->next) arr[i++] = s;
    g_sort_mode = mode;
    qsort(arr, g_count, sizeof(Student *), compare_students);
    print_header();
    for (i = 0; i < g_count; i++) print_student(arr[i]);
    free(arr);
    return 1;
}

static void do_stats(void) {
    if (!g_head) {
        printf("暂无数据\n");
        return;
    }
    double sum_math = 0, sum_english = 0, sum_c = 0, sum_total = 0;
    double max_total = -1, min_total = 1e9;
    Student *max_student = NULL;
    Student *min_student = NULL;
    int all_pass = 0, math_pass = 0, english_pass = 0, c_pass = 0;

    for (Student *s = g_head; s; s = s->next) {
        double t = total(s);
        sum_math += s->math;
        sum_english += s->english;
        sum_c += s->c;
        sum_total += t;
        if (t > max_total) {
            max_total = t;
            max_student = s;
        }
        if (t < min_total) {
            min_total = t;
            min_student = s;
        }
        if (s->math >= 60 && s->english >= 60 && s->c >= 60) all_pass++;
        if (s->math >= 60) math_pass++;
        if (s->english >= 60) english_pass++;
        if (s->c >= 60) c_pass++;
    }

    printf("学生人数: %zu\n", g_count);
    printf("数学平均: %.2f  及格率: %.1f%%\n", sum_math / g_count, 100.0 * math_pass / g_count);
    printf("英语平均: %.2f  及格率: %.1f%%\n", sum_english / g_count, 100.0 * english_pass / g_count);
    printf("C 平均:   %.2f  及格率: %.1f%%\n", sum_c / g_count, 100.0 * c_pass / g_count);
    printf("总分平均: %.2f\n", sum_total / g_count);
    printf("最高总分: %.2f (%s %s)\n", max_total, max_student->id, max_student->name);
    printf("最低总分: %.2f (%s %s)\n", min_total, min_student->id, min_student->name);
    printf("全科及格: %d 人 (%.1f%%)\n", all_pass, 100.0 * all_pass / g_count);
}

static int do_save(void) {
    if (!save_csv()) return 0;
    printf("已保存 %zu 条记录到 %s\n", g_count, DATA_FILE);
    return 1;
}

static int read_line(const char *prompt, char *buf, size_t cap) {
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)cap, stdin)) return 0;
    size_t n = strlen(buf);
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
    return 1;
}

static void menu(void) {
    char line[64];
    for (;;) {
        printf("\n=== 学生成绩管理系统 ===\n");
        printf("1. 添加学生\n");
        printf("2. 删除学生\n");
        printf("3. 修改成绩\n");
        printf("4. 搜索\n");
        printf("5. 列出全部\n");
        printf("6. 排序\n");
        printf("7. 统计\n");
        printf("8. 保存\n");
        printf("0. 退出\n");

        if (!read_line("请选择: ", line, sizeof(line))) break;
        int choice = atoi(line);
        if (choice == 0) break;

        if (choice == 1) {
            char id[MAX_ID], name[MAX_NAME], cls[MAX_CLASS], score[64];
            double math, english, c;
            if (!read_line("学号: ", id, sizeof(id))) return;
            if (!read_line("姓名: ", name, sizeof(name))) return;
            if (!read_line("班级: ", cls, sizeof(cls))) return;
            if (!read_line("数学: ", score, sizeof(score)) || !parse_double(score, &math)) {
                printf("数学成绩无效\n");
                continue;
            }
            if (!read_line("英语: ", score, sizeof(score)) || !parse_double(score, &english)) {
                printf("英语成绩无效\n");
                continue;
            }
            if (!read_line("C 语言: ", score, sizeof(score)) || !parse_double(score, &c)) {
                printf("C 语言成绩无效\n");
                continue;
            }
            do_add(id, name, cls, math, english, c);
        } else if (choice == 2) {
            char id[MAX_ID];
            if (!read_line("要删除的学号: ", id, sizeof(id))) return;
            do_delete(id);
        } else if (choice == 3) {
            char id[MAX_ID], score[64];
            double math, english, c;
            if (!read_line("学号: ", id, sizeof(id))) return;
            if (!read_line("新的数学成绩: ", score, sizeof(score)) || !parse_double(score, &math)) {
                printf("数学成绩无效\n");
                continue;
            }
            if (!read_line("新的英语成绩: ", score, sizeof(score)) || !parse_double(score, &english)) {
                printf("英语成绩无效\n");
                continue;
            }
            if (!read_line("新的 C 语言成绩: ", score, sizeof(score)) || !parse_double(score, &c)) {
                printf("C 语言成绩无效\n");
                continue;
            }
            do_update(id, math, english, c);
        } else if (choice == 4) {
            char keyword[64];
            if (!read_line("关键字: ", keyword, sizeof(keyword))) return;
            do_search(keyword);
        } else if (choice == 5) {
            do_list();
        } else if (choice == 6) {
            char field[32];
            if (!read_line("排序字段 (id/name/total/average/math/english/c): ", field, sizeof(field))) return;
            do_sort(field);
        } else if (choice == 7) {
            do_stats();
        } else if (choice == 8) {
            do_save();
        } else {
            printf("没有这个选项\n");
        }
    }
    save_csv();
}

static void usage(const char *prog) {
    printf("usage: %s [command]\n", prog);
    printf("  add <id> <name> <class> <math> <english> <c>\n");
    printf("  delete <id>\n");
    printf("  update <id> <math> <english> <c>\n");
    printf("  search <keyword>\n");
    printf("  list\n");
    printf("  sort <id|name|total|average|math|english|c>\n");
    printf("  stats\n");
    printf("  save\n");
    printf("不带参数运行会打开交互菜单。\n");
}

int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    load_csv();

    if (argc == 1) {
        menu();
        free_students();
        return 0;
    }

    const char *cmd = argv[1];
    int ok = 1;

    if (strcmp(cmd, "help") == 0 || strcmp(cmd, "--help") == 0 || strcmp(cmd, "-h") == 0) {
        usage(argv[0]);
    } else if (strcmp(cmd, "add") == 0) {
        if (argc != 8) {
            usage(argv[0]);
            ok = 0;
        } else {
            double math, english, c;
            if (!parse_double(argv[5], &math) ||
                !parse_double(argv[6], &english) ||
                !parse_double(argv[7], &c)) {
                fprintf(stderr, "成绩必须是数字\n");
                ok = 0;
            } else {
                ok = do_add(argv[2], argv[3], argv[4], math, english, c);
            }
        }
    } else if (strcmp(cmd, "delete") == 0) {
        if (argc != 3) {
            usage(argv[0]);
            ok = 0;
        } else {
            ok = do_delete(argv[2]);
        }
    } else if (strcmp(cmd, "update") == 0) {
        if (argc != 6) {
            usage(argv[0]);
            ok = 0;
        } else {
            double math, english, c;
            if (!parse_double(argv[3], &math) ||
                !parse_double(argv[4], &english) ||
                !parse_double(argv[5], &c)) {
                fprintf(stderr, "成绩必须是数字\n");
                ok = 0;
            } else {
                ok = do_update(argv[2], math, english, c);
            }
        }
    } else if (strcmp(cmd, "search") == 0) {
        if (argc != 3) {
            usage(argv[0]);
            ok = 0;
        } else {
            do_search(argv[2]);
        }
    } else if (strcmp(cmd, "list") == 0) {
        if (argc != 2) {
            usage(argv[0]);
            ok = 0;
        } else {
            do_list();
        }
    } else if (strcmp(cmd, "sort") == 0) {
        if (argc != 3) {
            usage(argv[0]);
            ok = 0;
        } else {
            ok = do_sort(argv[2]);
        }
    } else if (strcmp(cmd, "stats") == 0) {
        if (argc != 2) {
            usage(argv[0]);
            ok = 0;
        } else {
            do_stats();
        }
    } else if (strcmp(cmd, "save") == 0) {
        if (argc != 2) {
            usage(argv[0]);
            ok = 0;
        } else {
            ok = do_save();
        }
    } else {
        usage(argv[0]);
        ok = 0;
    }

    free_students();
    return ok ? 0 : 1;
}
