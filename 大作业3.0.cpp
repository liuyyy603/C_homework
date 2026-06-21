#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>   // 用于 _getch() 实现密码掩码

/* ========== 常量定义 ========== */
#define MAX_PRODUCTS 100
#define MAX_CUSTOMERS 100
#define MAX_RECORDS 500
#define MAX_OPINION_LEN 200
#define DEFAULT_THRESHOLD 10

/* ========== 结构体定义 ========== */

// 商品信息结构体
typedef struct {
    char id[20];
    char name[50];
    float purchase_price;
    float sell_price;
    char category[30];
    int stock;
    char batch[20];
    char expiry_date[15];
    int status;             // 0-上架;1-下架;2-已删除
    int alert_threshold;
} Product;

// 客户信息结构体
typedef struct {
    char phone[20];
    char password[20];
    int type;               // 0-普通客户 1-会员
    int points;             // 积分（会员有效）
} Customer;

// 财务记录结构体
typedef struct {
    char date[20];
    char product_id[20];
    char type[10];          // "income" 或 "expense"
    float amount;
    float profit;
    char customer_phone[20];
} FinanceRecord;

// 库存变动记录结构体
typedef struct {
    char date[20];
    char product_id[20];
    int quantity;
    char reason[50];
    char operator_name[20];
} StockRecord;

// 系统总状态
typedef struct {
    Product products[MAX_PRODUCTS];
    int product_count;
    Customer customers[MAX_CUSTOMERS];
    int customer_count;
    FinanceRecord finances[MAX_RECORDS];
    int finance_count;
    StockRecord stock_records[MAX_RECORDS];
    int stock_record_count;
    Customer current_user;
    int logged_in;          // 0-未登录 1-普通客户 2-会员
} AppState;

/* ========== 函数原型声明 ========== */

// ---- 刘雨 ----
void init_app_state(AppState *app);
void load_data(AppState *app);
void save_data(const AppState *app);
void show_main_menu();
void login_register_menu(AppState *app);
int login(AppState *app);
void register_customer(AppState *app, int type);
int find_password(AppState *app);
void client_menu(AppState *app);
void show_product_list(const AppState *app);
void manage_shopping_cart(AppState *app, int *cart_idx, int *cart_qty, int *cart_cnt);
void collect_opinion();
void checkout(AppState *app, const int *cart_idx, const int *cart_qty, int cart_cnt);

// ---- 宋妍萱 ----
void merchant_menu(AppState *app);
void product_management_menu(AppState *app);
void product_create(AppState *app);
void stock_in(AppState *app);
void stock_maintain(AppState *app);
void stock_check(AppState *app);
void product_off_shelf(AppState *app);
void stock_alert_and_replenish(AppState *app);
void sale_out(AppState *app, const char *product_id, int quantity, const char *customer_phone);
void sale_out_manual(AppState *app);   // 新增：商家手动销售出库

// ---- 王蕊 ----
void finance_menu(AppState *app);
void finance_query(AppState *app);
void points_exchange_record(AppState *app);
void cost_accounting(AppState *app);
void customer_management_menu(AppState *app);
void common_customer_menu(AppState *app);
void member_menu(AppState *app);
void do_checkout(AppState *app, const int *cart_idx, const int *cart_qty, int cart_cnt);
void record_consumption(AppState *app, const char *phone, const char *product_id, float amount, float profit);
void upgrade_to_member(AppState *app);

// ---- 工具函数 ----
void clear_input_buffer();
void get_current_time_str(char *buf, size_t size);
void get_password(char *pwd, int max_len);
int confirm_action(const char *msg);

/* ========== 工具函数实现 ========== */

void clear_input_buffer() {
    while (getchar() != '\n');
}

void get_current_time_str(char *buf, size_t size) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, size, "%Y-%m-%d %H:%M", tm);
}

// 密码输入：显示星号，不显示明文
void get_password(char *pwd, int max_len) {
    int i = 0;
    char ch;
    while (1) {
        ch = _getch();
        if (ch == '\r' || ch == '\n') {
            break;
        } else if (ch == '\b') {
            if (i > 0) {
                i--;
                printf("\b \b");
            }
        } else if (i < max_len - 1) {
            pwd[i++] = ch;
            printf("*");
        }
    }
    pwd[i] = '\0';
    printf("\n");
}

// 通用确认函数：返回1表示继续，0表示放弃
int confirm_action(const char *msg) {
    char ch;
    printf("%s (y/n): ", msg);
    scanf(" %c", &ch);
    clear_input_buffer();
    if (ch == 'y' || ch == 'Y') return 1;
    return 0;
}

/* ========== 数据加载与保存（刘雨） ========== */

void init_app_state(AppState *app) {
    app->product_count = 0;
    app->customer_count = 0;
    app->finance_count = 0;
    app->stock_record_count = 0;
    app->logged_in = 0;
    memset(&app->current_user, 0, sizeof(app->current_user));
}

// 初始化测试数据（仅在首次运行或数据为空时调用）
void init_default_data(AppState *app) {
    // ---------- 初始化20条商品 ----------
    const char *default_products[][9] = {
        {"P001", "苹果", "水果", "3.0", "5.0", "50", "2025-01", "2025-12", "10"},
        {"P002", "香蕉", "水果", "2.0", "3.5", "80", "2025-01", "2025-11", "10"},
        {"P003", "橙子", "水果", "2.5", "4.0", "60", "2025-02", "2025-10", "10"},
        {"P004", "牛奶", "乳制品", "8.0", "12.0", "40", "2025-03", "2025-09", "5"},
        {"P005", "酸奶", "乳制品", "5.0", "8.0", "35", "2025-03", "2025-08", "5"},
        {"P006", "面包", "烘焙", "4.0", "6.5", "30", "2025-04", "2025-07", "5"},
        {"P007", "蛋糕", "烘焙", "10.0", "15.0", "20", "2025-04", "2025-06", "5"},
        {"P008", "可乐", "饮料", "2.0", "3.0", "100", "2025-01", "2026-01", "20"},
        {"P009", "雪碧", "饮料", "2.0", "3.0", "90", "2025-01", "2026-01", "20"},
        {"P010", "矿泉水", "饮料", "0.8", "1.5", "200", "2025-01", "2026-12", "20"},
        {"P011", "薯片", "零食", "3.5", "5.5", "45", "2025-05", "2025-10", "8"},
        {"P012", "巧克力", "零食", "6.0", "9.0", "25", "2025-06", "2025-09", "8"},
        {"P013", "饼干", "零食", "4.0", "6.0", "50", "2025-06", "2025-11", "8"},
        {"P014", "鸡蛋", "生鲜", "5.0", "7.0", "60", "2025-07", "2025-08", "5"},
        {"P015", "猪肉", "生鲜", "15.0", "22.0", "30", "2025-07", "2025-08", "5"},
        {"P016", "鸡肉", "生鲜", "12.0", "18.0", "40", "2025-07", "2025-08", "5"},
        {"P017", "大米", "粮油", "20.0", "28.0", "100", "2025-01", "2026-12", "10"},
        {"P018", "面粉", "粮油", "15.0", "22.0", "80", "2025-02", "2026-11", "10"},
        {"P019", "食用油", "粮油", "40.0", "55.0", "50", "2025-03", "2026-10", "5"},
        {"P020", "酱油", "调味品", "5.0", "8.0", "70", "2025-04", "2026-09", "10"}
    };

    for (int i = 0; i < 20 && app->product_count < MAX_PRODUCTS; i++) {
        Product p;
        strcpy(p.id, default_products[i][0]);
        strcpy(p.name, default_products[i][1]);
        strcpy(p.category, default_products[i][2]);
        p.purchase_price = atof(default_products[i][3]);
        p.sell_price = atof(default_products[i][4]);
        p.stock = atoi(default_products[i][5]);
        strcpy(p.batch, default_products[i][6]);
        strcpy(p.expiry_date, default_products[i][7]);
        p.status = 0;   // 上架（测试数据允许上架）
        p.alert_threshold = atoi(default_products[i][8]);
        app->products[app->product_count++] = p;
    }

    // ---------- 初始化客户 ----------
    Customer c1;
    strcpy(c1.phone, "13800000001");
    strcpy(c1.password, "123456");
    c1.type = 0;
    c1.points = 0;
    app->customers[app->customer_count++] = c1;

    Customer c2;
    strcpy(c2.phone, "13900000001");
    strcpy(c2.password, "123456");
    c2.type = 1;
    c2.points = 100;
    app->customers[app->customer_count++] = c2;

    Customer c3;
    strcpy(c3.phone, "13800000002");
    strcpy(c3.password, "123456");
    c3.type = 0;
    c3.points = 0;
    app->customers[app->customer_count++] = c3;

    Customer c4;
    strcpy(c4.phone, "13900000002");
    strcpy(c4.password, "123456");
    c4.type = 1;
    c4.points = 200;
    app->customers[app->customer_count++] = c4;
}

void load_data(AppState *app) {
    FILE *fp;
    fp = fopen("products.dat", "rb");
    if (fp) {
        app->product_count = fread(app->products, sizeof(Product), MAX_PRODUCTS, fp);
        fclose(fp);
    }
    fp = fopen("customers.dat", "rb");
    if (fp) {
        app->customer_count = fread(app->customers, sizeof(Customer), MAX_CUSTOMERS, fp);
        fclose(fp);
    }
    fp = fopen("finances.dat", "rb");
    if (fp) {
        app->finance_count = fread(app->finances, sizeof(FinanceRecord), MAX_RECORDS, fp);
        fclose(fp);
    }
    fp = fopen("stock_records.dat", "rb");
    if (fp) {
        app->stock_record_count = fread(app->stock_records, sizeof(StockRecord), MAX_RECORDS, fp);
        fclose(fp);
    }

    // 如果没有加载到任何商品或文件不存在，则初始化默认数据
    if (app->product_count == 0) {
        init_default_data(app);
        save_data(app);
    }
}

void save_data(const AppState *app) {
    FILE *fp;
    fp = fopen("products.dat", "wb");
    if (fp) {
        fwrite(app->products, sizeof(Product), app->product_count, fp);
        fclose(fp);
    }
    fp = fopen("customers.dat", "wb");
    if (fp) {
        fwrite(app->customers, sizeof(Customer), app->customer_count, fp);
        fclose(fp);
    }
    fp = fopen("finances.dat", "wb");
    if (fp) {
        fwrite(app->finances, sizeof(FinanceRecord), app->finance_count, fp);
        fclose(fp);
    }
    fp = fopen("stock_records.dat", "wb");
    if (fp) {
        fwrite(app->stock_records, sizeof(StockRecord), app->stock_record_count, fp);
        fclose(fp);
    }
}

/* ========== 主函数及菜单框架（刘雨） ========== */

int main() {
    AppState app;
    init_app_state(&app);
    load_data(&app);

    int choice;
    while (1) {
        show_main_menu();
        printf("请选择操作：");
        if (scanf("%d", &choice) != 1) {
            printf("输入无效，请重试。\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();
        switch (choice) {
            case 1:
                login_register_menu(&app);
                break;
            case 2:
                merchant_menu(&app);
                break;
            case 3:
                printf("正在保存数据并退出...\n");
                save_data(&app);
                exit(0);
            default:
                printf("无效选项。\n");
        }
    }
    return 0;
}

void show_main_menu() {
    printf("\n===== 简易超市管理系统 =====\n");
    printf("1. 客户登录/注册\n");
    printf("2. 商家管理\n");
    printf("3. 退出系统\n");
}

/* ========== 登录注册模块（刘雨） ========== */

void login_register_menu(AppState *app) {
    int choice;
    while (1) {
        printf("\n--- 客户入口 ---\n");
        printf("1. 登录\n");
        printf("2. 注册（普通客户）\n");
        printf("3. 注册（会员）\n");
        printf("4. 找回密码\n");
        printf("5. 返回主菜单\n");
        printf("请选择：");
        if (scanf("%d", &choice) != 1) { clear_input_buffer(); continue; }
        clear_input_buffer();
        switch (choice) {
            case 1:
                if (login(app)) {
                    client_menu(app);
                    app->logged_in = 0;
                }
                break;
            case 2:
                register_customer(app, 0);
                save_data(app);
                break;
            case 3:
                register_customer(app, 1);
                save_data(app);
                break;
            case 4:
                find_password(app);
                save_data(app);
                break;
            case 5:
                return;
            default:
                printf("无效选项。\n");
        }
    }
}

// 登录：返回1成功，0失败
int login(AppState *app) {
    char phone[20], password[20];
    printf("手机号：");
    fgets(phone, sizeof(phone), stdin);
    phone[strcspn(phone, "\n")] = 0;

    printf("密码：");
    get_password(password, sizeof(password));

    for (int i = 0; i < app->customer_count; i++) {
        if (strcmp(app->customers[i].phone, phone) == 0 &&
            strcmp(app->customers[i].password, password) == 0) {
            app->current_user = app->customers[i];
            app->logged_in = (app->customers[i].type == 1) ? 2 : 1;
            printf("登录成功！欢迎%s（%s）\n", phone,
                   app->customers[i].type == 1 ? "会员" : "普通客户");
            return 1;
        }
    }
    printf("手机号或密码错误。\n");
    return 0;
}

// 注册新客户（type:0普通,1会员）
void register_customer(AppState *app, int type) {
    if (app->customer_count >= MAX_CUSTOMERS) {
        printf("客户数量已达上限。\n");
        return;
    }
    Customer newc;
    printf("请输入手机号：");
    fgets(newc.phone, sizeof(newc.phone), stdin);
    newc.phone[strcspn(newc.phone, "\n")] = 0;

    for (int i = 0; i < app->customer_count; i++) {
        if (strcmp(app->customers[i].phone, newc.phone) == 0) {
            printf("该手机号已注册。\n");
            return;
        }
    }

    printf("请设置密码：");
    get_password(newc.password, sizeof(newc.password));

    newc.type = type;
    newc.points = 0;
    app->customers[app->customer_count++] = newc;
    printf("注册成功！\n");
}

// 找回密码：重置密码
int find_password(AppState *app) {
    char phone[20];
    printf("请输入注册手机号：");
    fgets(phone, sizeof(phone), stdin);
    phone[strcspn(phone, "\n")] = 0;

    for (int i = 0; i < app->customer_count; i++) {
        if (strcmp(app->customers[i].phone, phone) == 0) {
            char new_pwd[20];
            printf("请输入新密码：");
            get_password(new_pwd, sizeof(new_pwd));
            strcpy(app->customers[i].password, new_pwd);
            printf("密码重置成功。\n");
            return 1;
        }
    }
    printf("未找到该手机号。\n");
    return 0;
}

/* ========== 客户端（刘雨） ========== */

void client_menu(AppState *app) {
    int cart_idx[MAX_PRODUCTS];
    int cart_qty[MAX_PRODUCTS];
    int cart_cnt = 0;

    int choice;
    while (1) {
        printf("\n--- 客户端菜单 ---\n");
        printf("1. 商品清单\n");
        printf("2. 购物车管理\n");
        printf("3. 结账\n");
        printf("4. 提交意见\n");
        printf("5. 返回\n");
        printf("请选择：");
        if (scanf("%d", &choice) != 1) { clear_input_buffer(); continue; }
        clear_input_buffer();
        switch (choice) {
            case 1:
                show_product_list(app);
                printf("是否将商品加入购物车？(y/n): ");
                char yn;
                scanf(" %c", &yn);
                clear_input_buffer();
                if (yn == 'y' || yn == 'Y') {
                    char prod_id[20];
                    int qty;
                    printf("输入商品编号：");
                    fgets(prod_id, sizeof(prod_id), stdin);
                    prod_id[strcspn(prod_id, "\n")] = 0;
                    printf("数量：");
                    scanf("%d", &qty);
                    clear_input_buffer();
                    int idx = -1;
                    for (int i = 0; i < app->product_count; i++) {
                        if (strcmp(app->products[i].id, prod_id) == 0 &&
                            app->products[i].status == 0) {
                            idx = i;
                            break;
                        }
                    }
                    if (idx == -1) {
                        printf("商品不存在或已下架。\n");
                    } else if (qty <= 0 || qty > app->products[idx].stock) {
                        printf("库存不足。\n");
                    } else {
                        cart_idx[cart_cnt] = idx;
                        cart_qty[cart_cnt] = qty;
                        cart_cnt++;
                        printf("已加入购物车。\n");
                    }
                }
                break;
            case 2:
                manage_shopping_cart(app, cart_idx, cart_qty, &cart_cnt);
                break;
            case 3:
                checkout(app, cart_idx, cart_qty, cart_cnt);
                cart_cnt = 0;
                break;
            case 4:
                collect_opinion();
                break;
            case 5:
                return;
            default:
                printf("无效选项。\n");
        }
    }
}

// ===== 修改：商品清单按分类分组显示 =====
void show_product_list(const AppState *app) {
    if (app->product_count == 0) {
        printf("暂无商品。\n");
        return;
    }

    // 收集所有品类（去重）
    char categories[MAX_PRODUCTS][30];
    int cat_count = 0;
    for (int i = 0; i < app->product_count; i++) {
        if (app->products[i].status != 0) continue;  // 只显示上架商品
        int found = 0;
        for (int j = 0; j < cat_count; j++) {
            if (strcmp(categories[j], app->products[i].category) == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            strcpy(categories[cat_count], app->products[i].category);
            cat_count++;
        }
    }

    // 按品类输出
    printf("\n========== 商品清单 ==========\n");
    for (int c = 0; c < cat_count; c++) {
        printf("\n【%s】\n", categories[c]);
        for (int i = 0; i < app->product_count; i++) {
            if (app->products[i].status == 0 &&
                strcmp(app->products[i].category, categories[c]) == 0) {
                printf("  编号：%s | 名称：%s | 售价：%.2f | 库存：%d\n",
                       app->products[i].id, app->products[i].name,
                       app->products[i].sell_price, app->products[i].stock);
            }
        }
    }
}

void manage_shopping_cart(AppState *app, int *cart_idx, int *cart_qty, int *cart_cnt) {
    if (*cart_cnt == 0) {
        printf("购物车为空。\n");
        return;
    }
    printf("\n--- 购物车 ---\n");
    for (int i = 0; i < *cart_cnt; i++) {
        int idx = cart_idx[i];
        printf("%d. %s | 数量：%d | 单价：%.2f\n", i+1, app->products[idx].name,
               cart_qty[i], app->products[idx].sell_price);
    }
    printf("1. 修改数量 2. 删除商品 3. 返回\n");
    int op;
    scanf("%d", &op);
    clear_input_buffer();
    if (op == 1) {
        printf("修改第几个商品：");
        int pos; scanf("%d", &pos); clear_input_buffer();
        if (pos >= 1 && pos <= *cart_cnt) {
            printf("新数量：");
            int qty; scanf("%d", &qty); clear_input_buffer();
            if (qty > 0 && qty <= app->products[cart_idx[pos-1]].stock) {
                cart_qty[pos-1] = qty;
                printf("已更新。\n");
            } else {
                printf("数量无效。\n");
            }
        }
    } else if (op == 2) {
        printf("删除第几个商品：");
        int pos; scanf("%d", &pos); clear_input_buffer();
        if (pos >= 1 && pos <= *cart_cnt) {
            for (int i = pos-1; i < *cart_cnt-1; i++) {
                cart_idx[i] = cart_idx[i+1];
                cart_qty[i] = cart_qty[i+1];
            }
            (*cart_cnt)--;
            printf("已删除。\n");
        }
    }
}

// 收集意见
void collect_opinion() {
    if (!confirm_action("确定要提交意见吗？")) {
        printf("已取消意见提交。\n");
        return;
    }
    char opinion[MAX_OPINION_LEN];
    printf("请输入您的意见：");
    fgets(opinion, sizeof(opinion), stdin);
    opinion[strcspn(opinion, "\n")] = 0;

    FILE *fp = fopen("opinions.txt", "a");
    if (fp) {
        time_t t = time(NULL);
        fprintf(fp, "[%s] %s\n", ctime(&t), opinion);
        fclose(fp);
        printf("感谢您的反馈！\n");
    } else {
        printf("意见保存失败。\n");
    }
}

void checkout(AppState *app, const int *cart_idx, const int *cart_qty, int cart_cnt) {
    if (cart_cnt == 0) {
        printf("购物车为空，无法结账。\n");
        return;
    }
    do_checkout(app, cart_idx, cart_qty, cart_cnt);
}

/* ========== 商家端主菜单（刘雨搭建框架） ========== */

void merchant_menu(AppState *app) {
    char admin_pwd[20];
    printf("请输入商家管理密码：");
    get_password(admin_pwd, sizeof(admin_pwd));
    if (strcmp(admin_pwd, "admin123") != 0) {
        printf("密码错误。\n");
        return;
    }

    int choice;
    while (1) {
        printf("\n===== 商家管理 =====\n");
        printf("1. 商品管理\n");
        printf("2. 财务管理\n");
        printf("3. 客户管理\n");
        printf("4. 返回主菜单\n");
        printf("选择：");
        if (scanf("%d", &choice) != 1) { clear_input_buffer(); continue; }
        clear_input_buffer();
        switch (choice) {
            case 1: product_management_menu(app); break;
            case 2: finance_menu(app); break;
            case 3: customer_management_menu(app); break;
            case 4: return;
            default: printf("无效选项。\n");
        }
    }
}

/* ========== 商品管理模块（宋妍萱） ========== */

// ===== 修改：菜单增加“7. 销售出库（手动）”，原返回变为8 =====
void product_management_menu(AppState *app) {
    int op;
    while (1) {
        printf("\n--- 商品管理 ---\n");
        printf("1. 商品建档\n");
        printf("2. 入库管理\n");
        printf("3. 库存维护\n");
        printf("4. 库存盘点\n");
        printf("5. 商品下架/删除\n");
        printf("6. 库存预警与补货\n");
        printf("7. 销售出库（手动）\n");   // 新增
        printf("8. 返回\n");
        printf("选择：");
        if (scanf("%d", &op) != 1) { clear_input_buffer(); continue; }
        clear_input_buffer();
        switch (op) {
            case 1: product_create(app); break;
            case 2: stock_in(app); break;
            case 3: stock_maintain(app); break;
            case 4: stock_check(app); break;
            case 5: product_off_shelf(app); break;
            case 6: stock_alert_and_replenish(app); break;
            case 7: sale_out_manual(app); break;   // 新增
            case 8: return;
            default: printf("无效选项。\n");
        }
        save_data(app);
    }
}

// ===== 修改：商品建档默认下架（status=1） =====
void product_create(AppState *app) {
    if (!confirm_action("即将进行商品建档，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    if (app->product_count >= MAX_PRODUCTS) {
        printf("商品数量已达上限。\n");
        return;
    }
    Product p;
    printf("商品编号："); fgets(p.id, 20, stdin); p.id[strcspn(p.id, "\n")] = 0;
    printf("商品名称："); fgets(p.name, 50, stdin); p.name[strcspn(p.name, "\n")] = 0;
    printf("品类："); fgets(p.category, 30, stdin); p.category[strcspn(p.category, "\n")] = 0;
    printf("进价："); scanf("%f", &p.purchase_price);
    printf("售价："); scanf("%f", &p.sell_price);
    printf("批次："); clear_input_buffer(); fgets(p.batch, 20, stdin); p.batch[strcspn(p.batch, "\n")] = 0;
    printf("效期："); fgets(p.expiry_date, 15, stdin); p.expiry_date[strcspn(p.expiry_date, "\n")] = 0;
    p.stock = 0;
    p.status = 1;   // 默认下架，需入库后手动上架（通过修改状态）
    p.alert_threshold = DEFAULT_THRESHOLD;
    app->products[app->product_count++] = p;
    printf("商品建档成功（默认下架，请通过入库管理增加库存后再上架）。\n");
}

void stock_in(AppState *app) {
    if (!confirm_action("即将进行入库管理，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    char id[20];
    int qty;
    printf("入库商品编号："); fgets(id, 20, stdin); id[strcspn(id, "\n")] = 0;
    int idx = -1;
    for (int i = 0; i < app->product_count; i++) {
        if (strcmp(app->products[i].id, id) == 0 && app->products[i].status != 2) {
            idx = i; break;
        }
    }
    if (idx == -1) { printf("商品不存在。\n"); return; }
    printf("入库数量："); scanf("%d", &qty); clear_input_buffer();
    if (qty <= 0) { printf("数量需为正数。\n"); return; }
    app->products[idx].stock += qty;

    // 如果当前是下架状态且库存大于0，可提示是否上架
    if (app->products[idx].status == 1 && app->products[idx].stock > 0) {
        printf("商品当前为下架状态，是否上架？(y/n): ");
        char ch; scanf(" %c", &ch); clear_input_buffer();
        if (ch == 'y' || ch == 'Y') {
            app->products[idx].status = 0;
            printf("已上架。\n");
        }
    }

    if (app->stock_record_count < MAX_RECORDS) {
        StockRecord sr;
        get_current_time_str(sr.date, sizeof(sr.date));
        strcpy(sr.product_id, id);
        sr.quantity = qty;
        strcpy(sr.reason, "采购入库");
        strcpy(sr.operator_name, "商家");
        app->stock_records[app->stock_record_count++] = sr;
    }
    printf("入库成功，当前库存：%d\n", app->products[idx].stock);
}

void stock_maintain(AppState *app) {
    if (!confirm_action("即将进行库存维护，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    char id[20];
    int delta;
    char reason[50];
    printf("调整商品编号："); fgets(id, 20, stdin); id[strcspn(id, "\n")] = 0;
    int idx = -1;
    for (int i = 0; i < app->product_count; i++) {
        if (strcmp(app->products[i].id, id) == 0 && app->products[i].status != 2) {
            idx = i; break;
        }
    }
    if (idx == -1) { printf("商品不存在。\n"); return; }
    printf("调整数量（正数增加，负数减少）："); scanf("%d", &delta); clear_input_buffer();
    if (app->products[idx].stock + delta < 0) {
        printf("调整后库存不能为负。\n"); return;
    }
    printf("调整原因："); fgets(reason, 50, stdin); reason[strcspn(reason, "\n")] = 0;
    app->products[idx].stock += delta;

    if (app->stock_record_count < MAX_RECORDS) {
        StockRecord sr;
        get_current_time_str(sr.date, sizeof(sr.date));
        strcpy(sr.product_id, id);
        sr.quantity = delta;
        strcpy(sr.reason, reason);
        strcpy(sr.operator_name, "商家");
        app->stock_records[app->stock_record_count++] = sr;
    }
    printf("调整完成，当前库存：%d\n", app->products[idx].stock);
}

void stock_check(AppState *app) {
    if (!confirm_action("即将进行库存盘点，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    char cat[30];
    printf("请输入要盘点的品类（输入\"全部\"盘点所有）：");
    fgets(cat, 30, stdin);
    cat[strcspn(cat, "\n")] = 0;
    int all = (strcmp(cat, "全部") == 0);

    printf("\n===== 库存盘点 =====\n");
    for (int i = 0; i < app->product_count; i++) {
        if (app->products[i].status == 2) continue;
        if (all || strcmp(app->products[i].category, cat) == 0) {
            printf("%s (%s) 系统存量：%d\n", app->products[i].name, app->products[i].id,
                   app->products[i].stock);
            printf("实盘数量：");
            int actual;
            scanf("%d", &actual);
            clear_input_buffer();
            if (actual != app->products[i].stock) {
                int diff = actual - app->products[i].stock;
                app->products[i].stock = actual;
                if (app->stock_record_count < MAX_RECORDS) {
                    StockRecord sr;
                    get_current_time_str(sr.date, sizeof(sr.date));
                    strcpy(sr.product_id, app->products[i].id);
                    sr.quantity = diff;
                    strcpy(sr.reason, "盘点调整");
                    strcpy(sr.operator_name, "商家");
                    app->stock_records[app->stock_record_count++] = sr;
                }
                printf("已自动调整差异(%+d)。\n", diff);
            }
        }
    }
    printf("盘点结束。\n");
}

void product_off_shelf(AppState *app) {
    if (!confirm_action("即将进行商品下架/删除，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    char id[20];
    printf("要下架/删除的商品编号：");
    fgets(id, 20, stdin);
    id[strcspn(id, "\n")] = 0;
    for (int i = 0; i < app->product_count; i++) {
        if (strcmp(app->products[i].id, id) == 0) {
            int op;
            printf("1.下架 2.删除（逻辑删除）: ");
            scanf("%d", &op); clear_input_buffer();
            if (op == 1) app->products[i].status = 1;
            else if (op == 2) app->products[i].status = 2;
            printf("操作成功。\n");
            return;
        }
    }
    printf("未找到商品。\n");
}

void stock_alert_and_replenish(AppState *app) {
    if (!confirm_action("查看库存预警并补货，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    printf("\n--- 库存预警商品 ---\n");
    int found = 0;
    for (int i = 0; i < app->product_count; i++) {
        if (app->products[i].status == 0 && app->products[i].stock < app->products[i].alert_threshold) {
            printf("%s (%s) 库存不足，当前：%d，阈值：%d\n",
                   app->products[i].name, app->products[i].id, app->products[i].stock,
                   app->products[i].alert_threshold);
            found = 1;
        }
    }
    if (!found) printf("所有商品库存正常。\n");
    else {
        printf("是否进行补货？(y/n): ");
        char c; scanf(" %c", &c); clear_input_buffer();
        if (c == 'y' || c == 'Y') stock_in(app);
    }
}

// 原有的 sale_out（被结账调用）
void sale_out(AppState *app, const char *product_id, int quantity, const char *customer_phone) {
    for (int i = 0; i < app->product_count; i++) {
        if (strcmp(app->products[i].id, product_id) == 0 && app->products[i].status == 0) {
            if (app->products[i].stock >= quantity) {
                app->products[i].stock -= quantity;
                if (app->stock_record_count < MAX_RECORDS) {
                    StockRecord sr;
                    get_current_time_str(sr.date, sizeof(sr.date));
                    strcpy(sr.product_id, product_id);
                    sr.quantity = -quantity;
                    strcpy(sr.reason, "销售出库（客户结账）");
                    strcpy(sr.operator_name, "系统");
                    app->stock_records[app->stock_record_count++] = sr;
                }
            }
            break;
        }
    }
}

// ===== 新增：商家手动销售出库 =====
void sale_out_manual(AppState *app) {
    if (!confirm_action("即将进行手动销售出库，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    char id[20];
    int qty;
    printf("销售商品编号：");
    fgets(id, 20, stdin);
    id[strcspn(id, "\n")] = 0;
    int idx = -1;
    for (int i = 0; i < app->product_count; i++) {
        if (strcmp(app->products[i].id, id) == 0 && app->products[i].status == 0) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        printf("商品不存在或未上架。\n");
        return;
    }
    printf("销售数量：");
    scanf("%d", &qty);
    clear_input_buffer();
    if (qty <= 0) {
        printf("数量必须为正。\n");
        return;
    }
    if (qty > app->products[idx].stock) {
        printf("库存不足（当前库存：%d）。\n", app->products[idx].stock);
        return;
    }
    // 扣减库存
    app->products[idx].stock -= qty;
    // 记录库存变动
    if (app->stock_record_count < MAX_RECORDS) {
        StockRecord sr;
        get_current_time_str(sr.date, sizeof(sr.date));
        strcpy(sr.product_id, id);
        sr.quantity = -qty;
        strcpy(sr.reason, "销售出库（手动）");
        strcpy(sr.operator_name, "商家");
        app->stock_records[app->stock_record_count++] = sr;
    }
    printf("销售成功，剩余库存：%d\n", app->products[idx].stock);
}

/* ========== 财务管理模块（王蕊） ========== */

void finance_menu(AppState *app) {
    int op;
    while (1) {
        printf("\n--- 财务管理 ---\n");
        printf("1. 收支查询\n");
        printf("2. 积分兑换记录查询\n");
        printf("3. 成本核算\n");
        printf("4. 返回\n");
        printf("选择：");
        scanf("%d", &op); clear_input_buffer();
        switch (op) {
            case 1: finance_query(app); break;
            case 2: points_exchange_record(app); break;
            case 3: cost_accounting(app); break;
            case 4: return;
            default: printf("无效选项。\n");
        }
    }
}

// ===== 修改：收支查询增加时间、类型筛选，统计收入/支出/利润 =====
void finance_query(AppState *app) {
    if (!confirm_action("进行收支查询，是否继续？")) {
        printf("已取消。\n");
        return;
    }

    // 输入时间范围
    char start_date[20], end_date[20];
    printf("请输入开始日期（格式：YYYY-MM-DD，留空表示不限）：");
    fgets(start_date, sizeof(start_date), stdin);
    start_date[strcspn(start_date, "\n")] = 0;
    printf("请输入结束日期（格式：YYYY-MM-DD，留空表示不限）：");
    fgets(end_date, sizeof(end_date), stdin);
    end_date[strcspn(end_date, "\n")] = 0;

    // 输入交易类型
    int type_choice;
    printf("交易类型：1.全部 2.收入 3.支出：");
    scanf("%d", &type_choice);
    clear_input_buffer();

    float total_income = 0, total_expense = 0, total_profit = 0;
    printf("\n========= 收支明细 =========\n");
    for (int i = 0; i < app->finance_count; i++) {
        // 时间筛选
        int date_ok = 1;
        if (strlen(start_date) > 0 && strcmp(app->finances[i].date, start_date) < 0) date_ok = 0;
        if (strlen(end_date) > 0 && strcmp(app->finances[i].date, end_date) > 0) date_ok = 0;
        if (!date_ok) continue;

        // 类型筛选
        int type_ok = 0;
        if (type_choice == 1) type_ok = 1;
        else if (type_choice == 2 && strcmp(app->finances[i].type, "income") == 0) type_ok = 1;
        else if (type_choice == 3 && strcmp(app->finances[i].type, "expense") == 0) type_ok = 1;
        if (!type_ok) continue;

        // 输出
        printf("%s | %s | %s | 金额:%.2f | 利润:%.2f\n",
               app->finances[i].date, app->finances[i].product_id,
               app->finances[i].type, app->finances[i].amount, app->finances[i].profit);

        // 统计
        if (strcmp(app->finances[i].type, "income") == 0) {
            total_income += app->finances[i].amount;
            total_profit += app->finances[i].profit;
        } else if (strcmp(app->finances[i].type, "expense") == 0) {
            total_expense += app->finances[i].amount;
        }
    }
    printf("总收入：%.2f，总支出：%.2f，总利润：%.2f\n", total_income, total_expense, total_profit);
}

void points_exchange_record(AppState *app) {
    if (!confirm_action("查看积分兑换记录，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    printf("\n--- 积分兑换记录 ---\n");
    int found = 0;
    for (int i = 0; i < app->finance_count; i++) {
        if (strcmp(app->finances[i].type, "expense") == 0 &&
            strstr(app->finances[i].customer_phone, "积分兑换") != NULL) {
            printf("%s | %s | 消耗积分价值:%.2f\n",
                   app->finances[i].date, app->finances[i].customer_phone,
                   app->finances[i].amount);
            found = 1;
        }
    }
    if (!found) printf("暂无积分兑换记录。\n");
}

void cost_accounting(AppState *app) {
    if (!confirm_action("进行成本核算，是否继续？")) {
        printf("已取消。\n");
        return;
    }
    printf("\n--- 成本核算（按商品） ---\n");
    for (int i = 0; i < app->product_count; i++) {
        if (app->products[i].status == 2) continue;
        float total_profit = 0, total_income = 0;
        for (int j = 0; j < app->finance_count; j++) {
            if (strcmp(app->finances[j].product_id, app->products[i].id) == 0 &&
                strcmp(app->finances[j].type, "income") == 0) {
                total_income += app->finances[j].amount;
                total_profit += app->finances[j].profit;
            }
        }
        if (total_income > 0) {
            printf("%s: 总销售额 %.2f，毛利 %.2f\n",
                   app->products[i].name, total_income, total_profit);
        }
    }
}

/* ========== 客户管理模块（王蕊） ========== */

void customer_management_menu(AppState *app) {
    int op;
    while (1) {
        printf("\n--- 客户管理 ---\n");
        printf("1. 普通客户管理\n");
        printf("2. 会员管理\n");
        printf("3. 返回\n");
        printf("选择：");
        scanf("%d", &op); clear_input_buffer();
        switch (op) {
            case 1: common_customer_menu(app); break;
            case 2: member_menu(app); break;
            case 3: return;
            default: printf("无效选项。\n");
        }
    }
}

// 普客管理
void common_customer_menu(AppState *app) {
    int op;
    char phone[20], new_phone[20];
    while (1) {
        printf("\n--- 普通客户管理 ---\n");
        printf("1. 注册\n");
        printf("2. 信息修改\n");
        printf("3. 注销\n");
        printf("4. 消费记录查询\n");
        printf("5. 升级为会员\n");
        printf("6. 返回\n");
        printf("选择：");
        scanf("%d", &op); clear_input_buffer();
        switch (op) {
            case 1: register_customer(app, 0); break;
            case 2:
                printf("原手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                for (int i = 0; i < app->customer_count; i++) {
                    if (strcmp(app->customers[i].phone, phone) == 0 && app->customers[i].type == 0) {
                        printf("新手机号："); fgets(new_phone, 20, stdin); new_phone[strcspn(new_phone, "\n")] = 0;
                        strcpy(app->customers[i].phone, new_phone);
                        printf("修改成功。\n"); break;
                    }
                }
                break;
            case 3:
                printf("手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                for (int i = 0; i < app->customer_count; i++) {
                    if (strcmp(app->customers[i].phone, phone) == 0 && app->customers[i].type == 0) {
                        for (int j = i; j < app->customer_count-1; j++)
                            app->customers[j] = app->customers[j+1];
                        app->customer_count--;
                        printf("已注销。\n"); break;
                    }
                }
                break;
            case 4:
                printf("手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                printf("消费记录：\n");
                for (int i = 0; i < app->finance_count; i++) {
                    if (strcmp(app->finances[i].customer_phone, phone) == 0)
                        printf("%s 商品%s 金额%.2f\n", app->finances[i].date,
                               app->finances[i].product_id, app->finances[i].amount);
                }
                break;
            case 5:
                upgrade_to_member(app);
                break;
            case 6:
                return;
            default:
                printf("无效选项。\n");
        }
        save_data(app);
    }
}

// 普通客户升级为会员（积分继承）
void upgrade_to_member(AppState *app) {
    char phone[20];
    printf("请输入要升级的普通客户手机号：");
    fgets(phone, 20, stdin);
    phone[strcspn(phone, "\n")] = 0;

    for (int i = 0; i < app->customer_count; i++) {
        if (strcmp(app->customers[i].phone, phone) == 0) {
            if (app->customers[i].type == 1) {
                printf("该客户已经是会员。\n");
                return;
            }
            app->customers[i].type = 1;
            printf("升级成功！当前积分：%d\n", app->customers[i].points);
            return;
        }
    }
    printf("未找到该手机号。\n");
}

// 会员管理
// ===== 修改：积分兑换时检查库存 =====
void member_menu(AppState *app) {
    int op;
    char phone[20];
    while (1) {
        printf("\n--- 会员管理 ---\n");
        printf("1. 注册\n");
        printf("2. 信息修改\n");
        printf("3. 注销\n");
        printf("4. 积分兑换\n");
        printf("5. 消费记录查询\n");
        printf("6. 返回\n");
        printf("选择：");
        scanf("%d", &op); clear_input_buffer();
        switch (op) {
            case 1: register_customer(app, 1); break;
            case 2: {
                printf("会员手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                for (int i = 0; i < app->customer_count; i++) {
                    if (strcmp(app->customers[i].phone, phone) == 0 && app->customers[i].type == 1) {
                        char new_phone[20];
                        printf("新手机号："); fgets(new_phone, 20, stdin); new_phone[strcspn(new_phone, "\n")] = 0;
                        strcpy(app->customers[i].phone, new_phone);
                        printf("修改成功。\n"); break;
                    }
                }
                break;
            }
            case 3:
                printf("手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                for (int i = 0; i < app->customer_count; i++) {
                    if (strcmp(app->customers[i].phone, phone) == 0 && app->customers[i].type == 1) {
                        for (int j = i; j < app->customer_count-1; j++)
                            app->customers[j] = app->customers[j+1];
                        app->customer_count--;
                        printf("已注销。\n"); break;
                    }
                }
                break;
            case 4: {
                printf("会员手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                int mem_idx = -1;
                for (int i = 0; i < app->customer_count; i++) {
                    if (strcmp(app->customers[i].phone, phone) == 0 && app->customers[i].type == 1) {
                        mem_idx = i; break;
                    }
                }
                if (mem_idx == -1) { printf("会员不存在。\n"); break; }
                printf("当前积分：%d，可兑换商品如下（每积分抵扣0.1元）：\n", app->customers[mem_idx].points);
                // 显示有库存且上架的商品
                int has_stock = 0;
                for (int i = 0; i < app->product_count; i++) {
                    if (app->products[i].status == 0 && app->products[i].stock > 0) {
                        printf("%s 售价%.2f (库存%d)\n", app->products[i].name,
                               app->products[i].sell_price, app->products[i].stock);
                        has_stock = 1;
                    }
                }
                if (!has_stock) {
                    printf("暂无库存商品可兑换。\n");
                    break;
                }
                printf("输入兑换商品编号：");
                char prod_id[20]; fgets(prod_id, 20, stdin); prod_id[strcspn(prod_id, "\n")] = 0;
                int prod_idx = -1;
                for (int i = 0; i < app->product_count; i++) {
                    if (strcmp(app->products[i].id, prod_id) == 0 && app->products[i].status == 0) {
                        prod_idx = i; break;
                    }
                }
                if (prod_idx == -1) { printf("商品不存在或未上架。\n"); break; }
                // ===== 检查库存 =====
                if (app->products[prod_idx].stock <= 0) {
                    printf("该商品库存不足，无法兑换。\n");
                    break;
                }
                int points_needed = (int)(app->products[prod_idx].sell_price * 10);
                if (app->customers[mem_idx].points < points_needed) {
                    printf("积分不足。\n");
                } else {
                    app->customers[mem_idx].points -= points_needed;
                    if (app->finance_count < MAX_RECORDS) {
                        FinanceRecord fr;
                        get_current_time_str(fr.date, sizeof(fr.date));
                        strcpy(fr.product_id, prod_id);
                        strcpy(fr.type, "expense");
                        fr.amount = app->products[prod_idx].sell_price;
                        fr.profit = 0;
                        snprintf(fr.customer_phone, sizeof(fr.customer_phone), "%s 积分兑换", phone);
                        app->finances[app->finance_count++] = fr;
                    }
                    app->products[prod_idx].stock--;
                    printf("兑换成功！\n");
                }
                break;
            }
            case 5:
                printf("手机号："); fgets(phone, 20, stdin); phone[strcspn(phone, "\n")] = 0;
                printf("消费记录：\n");
                for (int i = 0; i < app->finance_count; i++) {
                    if (strcmp(app->finances[i].customer_phone, phone) == 0)
                        printf("%s 商品%s 金额%.2f\n", app->finances[i].date,
                               app->finances[i].product_id, app->finances[i].amount);
                }
                break;
            case 6: return;
            default: printf("无效选项。\n");
        }
        save_data(app);
    }
}

// 添加消费记录
void record_consumption(AppState *app, const char *phone, const char *product_id, float amount, float profit) {
    if (app->finance_count >= MAX_RECORDS) return;
    FinanceRecord fr;
    get_current_time_str(fr.date, sizeof(fr.date));
    strcpy(fr.product_id, product_id);
    strcpy(fr.type, "income");
    fr.amount = amount;
    fr.profit = profit;
    strcpy(fr.customer_phone, phone);
    app->finances[app->finance_count++] = fr;
}

/* ========== 结账功能（王蕊） ========== */

void do_checkout(AppState *app, const int *cart_idx, const int *cart_qty, int cart_cnt) {
    if (app->logged_in == 0) {
        printf("请先登录。\n");
        return;
    }
    if (!confirm_action("确认要结账吗？")) {
        printf("已取消结账。\n");
        return;
    }

    float total = 0;
    for (int i = 0; i < cart_cnt; i++) {
        int idx = cart_idx[i];
        total += app->products[idx].sell_price * cart_qty[i];
    }

    float discount = 1.0;
    int use_points = 0;
    if (app->logged_in == 2) {
        discount = 0.9;
        printf("您是会员，享受9折优惠。是否使用积分抵扣？(1积分抵0.1元，当前积分%d，y/n): ",
               app->current_user.points);
        char yn; scanf(" %c", &yn); clear_input_buffer();
        if (yn == 'y' || yn == 'Y') {
            printf("要使用的积分数：");
            scanf("%d", &use_points);
            clear_input_buffer();
            if (use_points > app->current_user.points) use_points = app->current_user.points;
            float points_deduct = use_points * 0.1f;
            if (points_deduct > total * discount) points_deduct = total * discount;
            total = total * discount - points_deduct;
            app->current_user.points -= use_points;
            printf("抵扣后需支付：%.2f\n", total);
        } else {
            total *= discount;
        }
    }

    printf("实际支付金额：%.2f\n", total);

    for (int i = 0; i < cart_cnt; i++) {
        int idx = cart_idx[i];
        if (app->products[idx].stock >= cart_qty[i]) {
            sale_out(app, app->products[idx].id, cart_qty[i], app->current_user.phone);
            float profit = (app->products[idx].sell_price - app->products[idx].purchase_price) * cart_qty[i];
            record_consumption(app, app->current_user.phone, app->products[idx].id,
                               app->products[idx].sell_price * cart_qty[i], profit);
        } else {
            printf("商品%s库存不足，部分未结算。\n", app->products[idx].name);
        }
    }

    if (app->logged_in == 2) {
        int add_points = (int)(total / 10);
        app->current_user.points += add_points;
        for (int i = 0; i < app->customer_count; i++) {
            if (strcmp(app->customers[i].phone, app->current_user.phone) == 0) {
                app->customers[i].points = app->current_user.points;
                break;
            }
        }
        printf("本次消费获得积分：%d，当前总积分：%d\n", add_points, app->current_user.points);
    }
    printf("结账完成，感谢您的购买！\n");
    save_data(app);
}
