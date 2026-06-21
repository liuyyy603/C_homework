/*
 * 简易超市管理系统
 * 成员：刘雨（组长）、宋妍萱、王蕊
 * 编译环境：支持C99及以上（如GCC、Clang）
 * 运行说明：首次运行会自动生成所需的数据文件，请勿手动删除 .dat 文件。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ========== 常量定义 ========== */
#define MAX_PRODUCTS 100      // 最大商品种类数
#define MAX_CUSTOMERS 100     // 最大客户数
#define MAX_RECORDS 500       // 最大财务/库存记录数
#define MAX_OPINION_LEN 200   // 意见最大长度
#define DEFAULT_THRESHOLD 10  // 默认库存预警阈值

/* ========== 结构体定义 ========== */

// 商品信息结构体
typedef struct {
    char id[20];
    char name[50];
    float purchase_price;   // 进价
    float sell_price;       // 售价
    char category[30];      // 品类
    int stock;              // 当前库存数量
    char batch[20];         // 批次
    char expiry_date[15];   // 效期
    int status;             // 0-上架 1-下架 2-已删除
    int alert_threshold;    // 库存预警阈值
} Product;

// 客户信息结构体（普通客户和会员共用）
typedef struct {
    char phone[20];         // 手机号作为账号
    char password[20];
    int type;               // 0-普通客户 1-会员
    int points;             // 积分（仅会员有效）
} Customer;

// 财务记录结构体
typedef struct {
    char date[20];          // 日期时间
    char product_id[20];    // 商品编号
    char type[10];          // "income" 或 "expense"
    float amount;           // 金额
    float profit;           // 本笔利润（收入-成本）
    char customer_phone[20]; // 关联客户手机号
} FinanceRecord;

// 库存变动记录结构体
typedef struct {
    char date[20];
    char product_id[20];
    int quantity;           // 正数入库，负数出库
    char reason[50];        // 变动原因
    char operator_name[20]; // 操作员
} StockRecord;

// 系统总状态结构体（无全局变量，所有数据均在此维护）
typedef struct {
    Product products[MAX_PRODUCTS];
    int product_count;

    Customer customers[MAX_CUSTOMERS];
    int customer_count;

    FinanceRecord finances[MAX_RECORDS];
    int finance_count;

    StockRecord stock_records[MAX_RECORDS];
    int stock_record_count;

    // 当前登录用户信息（客户端使用）
    Customer current_user;
    int logged_in;          // 0-未登录 1-普通客户 2-会员
} AppState;

/* ========== 函数原型声明（各负责人模块） ========== */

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
// 销售出库（由结账内部调用，也可手动触发）
void sale_out(AppState *app, const char *product_id, int quantity, const char *customer_phone);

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

/* ========== 工具函数 ========== */
void clear_input_buffer() { while (getchar() != '\n'); }

void get_current_time_str(char *buf, size_t size) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, size, "%Y-%m-%d %H:%M", tm);
}

/* ========== 数据加载与保存（刘雨） ========== */
// 初始化状态
void init_app_state(AppState *app) {
    app->product_count = 0;
    app->customer_count = 0;
    app->finance_count = 0;
    app->stock_record_count = 0;
    app->logged_in = 0;
    memset(&app->current_user, 0, sizeof(app->current_user));
}

// 从文件加载所有数据
void load_data(AppState *app) {
    FILE *fp;
    // 加载商品
    fp = fopen("products.dat", "rb");
    if (fp) {
        app->product_count = fread(app->products, sizeof(Product), MAX_PRODUCTS, fp);
        fclose(fp);
    }
    // 加载客户
    fp = fopen("customers.dat", "rb");
    if (fp) {
        app->customer_count = fread(app->customers, sizeof(Customer), MAX_CUSTOMERS, fp);
        fclose(fp);
    }
    // 加载财务记录
    fp = fopen("finances.dat", "rb");
    if (fp) {
        app->finance_count = fread(app->finances, sizeof(FinanceRecord), MAX_RECORDS, fp);
        fclose(fp);
    }
    // 加载库存记录
    fp = fopen("stock_records.dat", "rb");
    if (fp) {
        app->stock_record_count = fread(app->stock_records, sizeof(StockRecord), MAX_RECORDS, fp);
        fclose(fp);
    }
}

// 保存所有数据到文件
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
            case 1:  // 登录注册（客户入口）
                login_register_menu(&app);
                break;
            case 2:  // 商家端
                merchant_menu(&app);
                break;
            case 3:  // 退出系统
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
                    app->logged_in = 0;  // 退出客户端后重置登录状态
                }
                break;
            case 2:
                register_customer(app, 0); // 普通客户
                save_data(app);
                break;
            case 3:
                register_customer(app, 1); // 会员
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
    fgets(password, sizeof(password), stdin);
    password[strcspn(password, "\n")] = 0;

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

    // 检查手机号是否已注册
    for (int i = 0; i < app->customer_count; i++) {
        if (strcmp(app->customers[i].phone, newc.phone) == 0) {
            printf("该手机号已注册。\n");
            return;
        }
    }

    printf("请设置密码：");
    fgets(newc.password, sizeof(newc.password), stdin);
    newc.password[strcspn(newc.password, "\n")] = 0;

    newc.type = type;
    newc.points = 0;
    app->customers[app->customer_count++] = newc;
    printf("注册成功！\n");
}

// 找回密码：通过手机号和预留信息（简化：直接重置密码）
int find_password(AppState *app) {
    char phone[20];
    printf("请输入注册手机号：");
    fgets(phone, sizeof(phone), stdin);
    phone[strcspn(phone, "\n")] = 0;

    for (int i = 0; i < app->customer_count; i++) {
        if (strcmp(app->customers[i].phone, phone) == 0) {
            char new_pwd[20];
            printf("请输入新密码：");
            fgets(new_pwd, sizeof(new_pwd), stdin);
            new_pwd[strcspn(new_pwd, "\n")] = 0;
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
    int cart_idx[MAX_PRODUCTS];  // 购物车商品在products数组中的索引
    int cart_qty[MAX_PRODUCTS];  // 对应数量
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
                // 在商品清单中可以将商品加入购物车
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
                    // 查找商品索引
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
                cart_cnt = 0;  // 清空购物车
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

// 展示商品清单（按品类分组）
void show_product_list(const AppState *app) {
    if (app->product_count == 0) {
        printf("暂无商品。\n");
        return;
    }
    printf("\n========== 商品清单 ==========\n");
    // 简单遍历显示所有上架商品
    for (int i = 0; i < app->product_count; i++) {
        if (app->products[i].status == 0) {
            printf("编号：%s | 名称：%s | 品类：%s | 售价：%.2f | 库存：%d\n",
                   app->products[i].id, app->products[i].name,
                   app->products[i].category, app->products[i].sell_price,
                   app->products[i].stock);
        }
    }
}

// 购物车管理（查看、修改、删除）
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

// 收集客户意见并追加到文件
void collect_opinion() {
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

// 结账中转函数（刘雨） —— 调用王蕊的结账实现
void checkout(AppState *app, const int *cart_idx, const int *cart_qty, int cart_cnt) {
    if (cart_cnt == 0) {
        printf("购物车为空，无法结账。\n");
        return;
    }
    do_checkout(app, cart_idx, cart_qty, cart_cnt);
}

/* ========== 商家端主菜单（刘雨搭建框架） ========== */
void merchant_menu(AppState *app) {
    // 简单的商家认证（固定账号）
    char admin_pwd[20];
    printf("请输入商家管理密码：");
    fgets(admin_pwd, sizeof(admin_pwd), stdin);
    admin_pwd[strcspn(admin_pwd, "\n")] = 0;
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
        printf("7. 返回\n");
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
            case 7: return;
            default: printf("无效选项。\n");
        }
        save_data(app); // 每次操作后自动保存
    }
}

// 商品建档
void product_create(AppState *app) {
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
    p.status = 0;          // 上架
    p.alert_threshold = DEFAULT_THRESHOLD;
    app->products[app->product_count++] = p;
    printf("商品建档成功。\n");
}

// 入库管理
void stock_in(AppState *app) {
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

    // 记录入库操作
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

// 库存维护（报损/报溢/调拨）
void stock_maintain(AppState *app) {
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

// 库存盘点
void stock_check(AppState *app) {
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
                // 记录差异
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

// 商品下架/删除
void product_off_shelf(AppState *app) {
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

// 库存预警与补货
void stock_alert_and_replenish(AppState *app) {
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

// 销售出库（通常由结账调用，也可手动补充）
void sale_out(AppState *app, const char *product_id, int quantity, const char *customer_phone) {
    for (int i = 0; i < app->product_count; i++) {
        if (strcmp(app->products[i].id, product_id) == 0 && app->products[i].status == 0) {
            if (app->products[i].stock >= quantity) {
                app->products[i].stock -= quantity;
                // 记录出库
                if (app->stock_record_count < MAX_RECORDS) {
                    StockRecord sr;
                    get_current_time_str(sr.date, sizeof(sr.date));
                    strcpy(sr.product_id, product_id);
                    sr.quantity = -quantity;
                    strcpy(sr.reason, "销售出库");
                    strcpy(sr.operator_name, "系统");
                    app->stock_records[app->stock_record_count++] = sr;
                }
            }
            break;
        }
    }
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

// 收支查询（简单按日期或商品筛选）
void finance_query(AppState *app) {
    printf("查询条件：1.全部 2.按商品编号 3.按客户手机号：");
    int t; scanf("%d", &t); clear_input_buffer();
    char filter[20] = "";
    if (t == 2) {
        printf("输入商品编号："); fgets(filter, 20, stdin); filter[strcspn(filter, "\n")] = 0;
    } else if (t == 3) {
        printf("输入客户手机号："); fgets(filter, 20, stdin); filter[strcspn(filter, "\n")] = 0;
    }

    float total_income = 0, total_profit = 0;
    printf("\n========= 收支明细 =========\n");
    for (int i = 0; i < app->finance_count; i++) {
        int match = 0;
        if (t == 1) match = 1;
        else if (t == 2 && strcmp(app->finances[i].product_id, filter) == 0) match = 1;
        else if (t == 3 && strcmp(app->finances[i].customer_phone, filter) == 0) match = 1;
        if (match) {
            printf("%s | %s | %s | 金额:%.2f | 利润:%.2f\n",
                   app->finances[i].date, app->finances[i].product_id,
                   app->finances[i].type, app->finances[i].amount, app->finances[i].profit);
            if (strcmp(app->finances[i].type, "income") == 0) {
                total_income += app->finances[i].amount;
                total_profit += app->finances[i].profit;
            }
        }
    }
    printf("总收入：%.2f，总利润：%.2f\n", total_income, total_profit);
}

// 积分兑换记录：会员通过积分兑换商品会生成特殊的支出记录，可在此查询
void points_exchange_record(AppState *app) {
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

// 成本核算：统计每个商品的进货总成本、销售收入及毛利
void cost_accounting(AppState *app) {
    // 简化为统计商品在财务记录中的利润累计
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
        printf("5. 返回\n");
        printf("选择：");
        scanf("%d", &op); clear_input_buffer();
        switch (op) {
            case 1: register_customer(app, 0); break;   // 复用刘雨的函数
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
            case 5: return;
            default: printf("无效选项。\n");
        }
        save_data(app);
    }
}

// 会员管理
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
                // 列出可兑换商品（价值在积分可抵扣范围内的简单处理）
                for (int i = 0; i < app->product_count; i++) {
                    if (app->products[i].status == 0) {
                        printf("%s 售价%.2f\n", app->products[i].name, app->products[i].sell_price);
                    }
                }
                printf("输入兑换商品编号：");
                char prod_id[20]; fgets(prod_id, 20, stdin); prod_id[strcspn(prod_id, "\n")] = 0;
                int prod_idx = -1;
                for (int i = 0; i < app->product_count; i++) {
                    if (strcmp(app->products[i].id, prod_id) == 0 && app->products[i].status == 0) {
                        prod_idx = i; break;
                    }
                }
                if (prod_idx == -1) { printf("商品不存在。\n"); break; }
                int points_needed = (int)(app->products[prod_idx].sell_price * 10); // 1积分=0.1元
                if (app->customers[mem_idx].points < points_needed) {
                    printf("积分不足。\n");
                } else {
                    app->customers[mem_idx].points -= points_needed;
                    // 记录积分兑换财务记录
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
                    // 库存扣减
                    if (app->products[prod_idx].stock > 0) {
                        app->products[prod_idx].stock--;
                    }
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

// 添加消费记录 (王蕊)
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

/* ========== 结账功能（王蕊，被刘雨客户端调用） ========== */
void do_checkout(AppState *app, const int *cart_idx, const int *cart_qty, int cart_cnt) {
    if (app->logged_in == 0) {
        printf("请先登录。\n");
        return;
    }
    float total = 0;
    // 计算总价
    for (int i = 0; i < cart_cnt; i++) {
        int idx = cart_idx[i];
        total += app->products[idx].sell_price * cart_qty[i];
    }

    float discount = 1.0;
    int use_points = 0;
    if (app->logged_in == 2) {  // 会员
        discount = 0.9;  // 默认9折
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

    // 扣减库存，生成销售出库和财务记录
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

    // 会员积分累积（每消费10元积1分）
    if (app->logged_in == 2) {
        int add_points = (int)(total / 10);
        app->current_user.points += add_points;
        // 同步更新customers数组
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
