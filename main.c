#include "display.h"
#include "touch.h"
#include <sys/time.h>

// 密码锁相关常量定义
#define PASSWORD_LENGTH 4       // 密码长度
#define CORRECT_PASSWORD "1234"  // 正确密码
#define BUTTON_SIZE 80          // 按键大小
#define BUTTON_SPACING 20       // 按键间距
#define SCREEN_WIDTH 1024       // 屏幕宽度
#define SCREEN_HEIGHT 600       // 屏幕高度

// 按键定义结构体
typedef struct {
    int x;                      // 按键左上角x坐标
    int y;                      // 按键左上角y坐标
    char value[10];             // 按键值（足够容纳中文）
} Button;

// 定义密码锁按键布局
Button buttons[] = {
    {SCREEN_WIDTH/2 - BUTTON_SIZE - BUTTON_SPACING/2, 150, "7"},
    {SCREEN_WIDTH/2, 150, "8"},
    {SCREEN_WIDTH/2 + BUTTON_SIZE + BUTTON_SPACING/2, 150, "9"},
    {SCREEN_WIDTH/2 - BUTTON_SIZE - BUTTON_SPACING/2, 250, "4"},
    {SCREEN_WIDTH/2, 250, "5"},
    {SCREEN_WIDTH/2 + BUTTON_SIZE + BUTTON_SPACING/2, 250, "6"},
    {SCREEN_WIDTH/2 - BUTTON_SIZE - BUTTON_SPACING/2, 350, "1"},
    {SCREEN_WIDTH/2, 350, "2"},
    {SCREEN_WIDTH/2 + BUTTON_SIZE + BUTTON_SPACING/2, 350, "3"},
    {SCREEN_WIDTH/2 - BUTTON_SIZE - BUTTON_SPACING/2, 450, "*"},
    {SCREEN_WIDTH/2, 450, "0"},
    {SCREEN_WIDTH/2 + BUTTON_SIZE + BUTTON_SPACING/2, 450, "#"},
    {200, 450, "Reset"}
};

// 定义主页面按钮布局
Button main_menu_buttons[] = {
    {150, 150, "Albums"},
    {450, 150, "Games"},
    {750, 150, "Drawing"},
    {150, 350, "Settings"},
    {450, 350, "Music"},
    {850, 500, "Back"}
};
#define MAIN_MENU_BUTTONS_COUNT sizeof(main_menu_buttons)/sizeof(main_menu_buttons[0])
#define MAIN_BUTTON_SIZE 180  // 主页面按钮大小

// 相册相关定义
#define ALBUM_BUTTON_SIZE 120

// 画板功能相关定义
#define COLOR_CIRCLE_SIZE 40
#define COLOR_CIRCLE_SPACING 60
#define COLOR_CIRCLE_Y 50

// 颜色选择按钮坐标
int color_circles[] = {
    100,  // 黄色
    160,  // 蓝色
    220,  // 绿色
    280   // 红色
};

// 颜色值定义
int colors[] = {
    0xFFFF00,  // 黄色
    0x0000FF,  // 蓝色
    0x00FF00,  // 绿色
    0xFF0000   // 红色
};

#define COLOR_COUNT sizeof(colors)/sizeof(colors[0])

// 返回按钮定义
#define DRAWING_BACK_BUTTON_X 800
#define DRAWING_BACK_BUTTON_Y 500
#define DRAWING_BACK_BUTTON_WIDTH 180
#define DRAWING_BACK_BUTTON_HEIGHT 60

// 画板全局变量
int current_color = 0xFFFF00;  // 默认黄色
int is_drawing = 0;  // 绘图状态：0-未绘图，1-正在绘图
int last_x = -1, last_y = -1;  // 上一个触摸点坐标
#define SLIDE_SHOW_INTERVAL 2000  // 幻灯片切换间隔（毫秒）

// 相册图片路径数组
char *album_images[] = {
    "/path/to/image1.bmp",
    "/path/to/image2.bmp",
    "/path/to/image3.bmp",
    "/path/to/image4.bmp"
};
#define ALBUM_IMAGE_COUNT sizeof(album_images)/sizeof(album_images[0])

// 相册按钮布局
Button album_buttons[] = {
    {100, 100, "Prev"},      // 上一张
    {800, 100, "Next"},      // 下一张
    {100, 450, "Slide"},     // 幻灯片
    {800, 450, "Back"}       // 返回
};
#define ALBUM_BUTTON_COUNT sizeof(album_buttons)/sizeof(album_buttons[0])

// 相册全局变量
int current_image_index = 0;
int slide_show_mode = 0;  // 0: 关闭, 1: 打开

// 绘制单个按键
void draw_button(int lcd_fd, Button btn, int color) {
    // 绘制按键背景
    color_to(lcd_fd, color, btn.x, btn.y, BUTTON_SIZE, BUTTON_SIZE);
    // 绘制按键边框
    color_to(lcd_fd, 0x000000, btn.x, btn.y, BUTTON_SIZE, 2);
    color_to(lcd_fd, 0x000000, btn.x, btn.y, 2, BUTTON_SIZE);
    color_to(lcd_fd, 0x000000, btn.x + BUTTON_SIZE - 2, btn.y, 2, BUTTON_SIZE);
    color_to(lcd_fd, 0x000000, btn.x, btn.y + BUTTON_SIZE - 2, BUTTON_SIZE, 2);
    
    // 在按键上显示文字
    int text_x = btn.x + (BUTTON_SIZE - strlen(btn.value) * 12) / 2;
    int text_y = btn.y + (BUTTON_SIZE - 14) / 2;
    draw_string(lcd_fd, btn.value, text_x, text_y, 0x000000);
}

// 显示密码输入界面
void show_password_screen(int lcd_fd) {
    // 清空屏幕为白色
    color_to(lcd_fd, 0xFFFFFF, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    
    // 绘制标题
    draw_string(lcd_fd, "Password Lock", SCREEN_WIDTH/2 - 50, 60, 0x000000);
    
    // 绘制所有按键
    for (int i = 0; i < sizeof(buttons)/sizeof(buttons[0]); i++) {
        if (i == sizeof(buttons)/sizeof(buttons[0]) - 1) {
            // 重置按钮使用红色
            draw_button(lcd_fd, buttons[i], 0xFF0000);
        } else {
            draw_button(lcd_fd, buttons[i], 0xCCCCCC);
        }
    }
}

// 绘制主页面按键（支持更大的按钮尺寸）
void draw_main_button(int lcd_fd, Button btn, int color) {
    // 绘制按键背景
    color_to(lcd_fd, color, btn.x, btn.y, MAIN_BUTTON_SIZE, MAIN_BUTTON_SIZE);
    // 绘制按键边框
    color_to(lcd_fd, 0x000000, btn.x, btn.y, MAIN_BUTTON_SIZE, 3);
    color_to(lcd_fd, 0x000000, btn.x, btn.y, 3, MAIN_BUTTON_SIZE);
    color_to(lcd_fd, 0x000000, btn.x + MAIN_BUTTON_SIZE - 3, btn.y, 3, MAIN_BUTTON_SIZE);
    color_to(lcd_fd, 0x000000, btn.x, btn.y + MAIN_BUTTON_SIZE - 3, MAIN_BUTTON_SIZE, 3);
    
    // 在按键上显示文字（居中）
    int text_x = btn.x + (MAIN_BUTTON_SIZE - strlen(btn.value) * 12) / 2;
    int text_y = btn.y + (MAIN_BUTTON_SIZE - 14) / 2;
    draw_string(lcd_fd, btn.value, text_x, text_y, 0x000000);
}

// 显示主页面菜单
void show_main_menu(int lcd_fd) {
    // 清空屏幕为浅蓝色
    color_to(lcd_fd, 0xE6F7FF, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    
    // 绘制标题
    draw_string(lcd_fd, "Main Menu", SCREEN_WIDTH/2 - 40, 60, 0x000000);
    
    // 绘制所有主页面按键
    for (int i = 0; i < MAIN_MENU_BUTTONS_COUNT; i++) {
        if (i == MAIN_MENU_BUTTONS_COUNT - 1) {
            // 返回按钮使用红色
            draw_main_button(lcd_fd, main_menu_buttons[i], 0xFF0000);
        } else {
            // 其他按钮使用浅灰色
            draw_main_button(lcd_fd, main_menu_buttons[i], 0xF0F0F0);
        }
    }
}

// 绘制相册按钮
void draw_album_button(int lcd_fd, Button btn, int color) {
    // 绘制按键背景
    color_to(lcd_fd, color, btn.x, btn.y, ALBUM_BUTTON_SIZE, ALBUM_BUTTON_SIZE/2);
    // 绘制按键边框
    color_to(lcd_fd, 0x000000, btn.x, btn.y, ALBUM_BUTTON_SIZE, 2);
    color_to(lcd_fd, 0x000000, btn.x, btn.y, 2, ALBUM_BUTTON_SIZE/2);
    color_to(lcd_fd, 0x000000, btn.x + ALBUM_BUTTON_SIZE - 2, btn.y, 2, ALBUM_BUTTON_SIZE/2);
    color_to(lcd_fd, 0x000000, btn.x, btn.y + ALBUM_BUTTON_SIZE/2 - 2, ALBUM_BUTTON_SIZE, 2);
    
    // 在按键上显示文字（居中）
    int text_x = btn.x + (ALBUM_BUTTON_SIZE - strlen(btn.value) * 12) / 2;
    int text_y = btn.y + (ALBUM_BUTTON_SIZE/2 - 14) / 2;
    draw_string(lcd_fd, btn.value, text_x, text_y, 0x000000);
}

// 显示相册界面
void show_album_screen(int lcd_fd) {
    // 清空屏幕为白色
    color_to(lcd_fd, 0xFFFFFF, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    
    // 绘制标题
    draw_string(lcd_fd, "Photo Album", SCREEN_WIDTH/2 - 50, 40, 0x000000);
    
    // 绘制所有相册按钮
    for (int i = 0; i < ALBUM_BUTTON_COUNT; i++) {
        if (i == ALBUM_BUTTON_COUNT - 1) {
            // 返回按钮使用红色
            draw_album_button(lcd_fd, album_buttons[i], 0xFF0000);
        } else {
            // 其他按钮使用浅灰色
            draw_album_button(lcd_fd, album_buttons[i], 0xCCCCCC);
        }
    }
    
    // 显示当前图片
    printf("[调试] 显示图片: %s\n", album_images[current_image_index]);
    // 调用show_bmp函数显示图片，图片居中显示
    // show_bmp(album_images[current_image_index], lcd_fd, SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 - 150);
    
    // 临时使用彩色方块代替图片显示
    color_to(lcd_fd, 0x8080FF, SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 - 150, 400, 300);
    
    // 显示当前图片索引
    char index_text[20];
    sprintf(index_text, "%d/%d", current_image_index + 1, ALBUM_IMAGE_COUNT);
    draw_string(lcd_fd, index_text, SCREEN_WIDTH/2 - 20, 400, 0x000000);
}

// 显示下一张图片（循环）
void show_next_image(int lcd_fd) {
    printf("[调试] 当前图片索引: %d, 准备切换到下一张\n", current_image_index);
    current_image_index++;
    if (current_image_index >= ALBUM_IMAGE_COUNT) {
        current_image_index = 0;  // 循环回到第一张
        printf("[调试] 已到最后一张，循环回到第一张\n");
    }
    
    // 重新显示相册界面以更新图片
    show_album_screen(lcd_fd);
    printf("[调试] 已显示下一张图片，当前索引: %d/%d\n", current_image_index + 1, ALBUM_IMAGE_COUNT);
}

// 显示上一张图片（循环）
void show_previous_image(int lcd_fd) {
    if (current_image_index <= 0) {
        current_image_index = ALBUM_IMAGE_COUNT - 1;  // 循环回到最后一张
    } else {
        current_image_index--;
    }
    
    // 重新显示相册界面以更新图片
    show_album_screen(lcd_fd);
    printf("[调试] 显示上一张图片，当前索引: %d\n", current_image_index);
}

// 切换幻灯片模式
void toggle_slide_show(int lcd_fd) {
    printf("[调试] 切换前幻灯片模式: %d\n", slide_show_mode);
    slide_show_mode = !slide_show_mode;
    printf("[调试] 切换后幻灯片模式: %d\n", slide_show_mode);
    
    // 更新幻灯片按钮的显示状态
    if (slide_show_mode) {
        // 幻灯片模式开启，按钮颜色变化
        draw_album_button(lcd_fd, album_buttons[2], 0x00FF00);  // 绿色表示开启
        printf("[调试] 幻灯片模式已开启，按钮已变色\n");
    } else {
        // 幻灯片模式关闭，恢复按钮颜色
        draw_album_button(lcd_fd, album_buttons[2], 0xCCCCCC);  // 灰色表示关闭
        printf("[调试] 幻灯片模式已关闭，按钮已恢复颜色\n");
    }
}

// 检查是否点击了相册按钮
int get_pressed_album_button(int x, int y) {
    for (int i = 0; i < ALBUM_BUTTON_COUNT; i++) {
        int btn_x1 = album_buttons[i].x;
        int btn_y1 = album_buttons[i].y;
        int btn_x2 = album_buttons[i].x + ALBUM_BUTTON_SIZE;
        int btn_y2 = album_buttons[i].y + ALBUM_BUTTON_SIZE/2;
        
        if (x >= btn_x1 && x <= btn_x2 && y >= btn_y1 && y <= btn_y2) {
            printf("[调试] 点击相册按钮: %s\n", album_buttons[i].value);
            return i;
        }
    }
    return -1; // 没有点击任何按钮
}

// 相册功能主函数
void photo_album(int lcd_fd) {
    // 初始化相册状态
    current_image_index = 0;
    slide_show_mode = 0;
    
    // 显示相册界面
    show_album_screen(lcd_fd);
    printf("[调试] 进入相册功能\n");
    
    // 用于幻灯片循环计数
    static int slide_show_counter = 0;  // 使用静态变量，在循环迭代之间保留值
    const int SLIDE_SHOW_LOOPS = 50000;  // 增加循环次数，确保有足够的延迟时间
    
    while (1) {
        int x, y;
        get_xy(&x, &y);
        
        // 打印当前幻灯片模式状态（仅用于调试）
        static int last_mode = -1;
        if (last_mode != slide_show_mode) {
            printf("[调试] 当前幻灯片模式: %s\n", slide_show_mode ? "开启" : "关闭");
            last_mode = slide_show_mode;
        }
        
        // 检查幻灯片模式是否需要切换图片（无论是否有触摸输入）
        if (slide_show_mode) {
            // 增加计数器
            slide_show_counter++;
            
            // 调试信息：打印计数器状态（更频繁）
            if (slide_show_counter % 100 == 0) {  // 每100次循环打印一次
                printf("[调试] 幻灯片计数器: %d/%d\n", slide_show_counter, SLIDE_SHOW_LOOPS);
            }
            
            // 检查是否到达切换次数
            if (slide_show_counter >= SLIDE_SHOW_LOOPS) {
                printf("[调试] 幻灯片计数器达到阈值，开始切换图片\n");
                show_next_image(lcd_fd);
                slide_show_counter = 0;  // 重置计数器
                printf("[调试] 幻灯片计数器已重置\n");
            }
        } else {
            // 幻灯片模式关闭时，重置计数器
            if (slide_show_counter > 0) {
                printf("[调试] 幻灯片模式关闭，计数器已重置\n");
                slide_show_counter = 0;
            }
        }
        
        // 触摸坐标边界检查
        if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
            usleep(10000); // 短暂延迟，减少CPU占用
            continue;
        }
        
        printf("[调试] 相册触摸坐标: (%d, %d)\n", x, y);
        
        // 检查是否点击了相册按钮
        int pressed_btn = get_pressed_album_button(x, y);
        if (pressed_btn != -1) {
            // 按钮按下视觉反馈
            if (pressed_btn == ALBUM_BUTTON_COUNT - 1) {
                draw_album_button(lcd_fd, album_buttons[pressed_btn], 0xFF3333);
            } else {
                draw_album_button(lcd_fd, album_buttons[pressed_btn], 0xAAAAAA);
            }
            usleep(100000);
            
            // 处理按钮点击事件
            switch (pressed_btn) {
                case 0: // 上一张
                    show_previous_image(lcd_fd);
                    // 重置幻灯片循环计数器
                    slide_show_counter = 0;
                    break;
                case 1: // 下一张
                    show_next_image(lcd_fd);
                    // 重置幻灯片循环计数器
                    slide_show_counter = 0;
                    break;
                case 2: // 幻灯片
                    toggle_slide_show(lcd_fd);
                    // 重置幻灯片循环计数器
                    slide_show_counter = 0;
                    break;
                case 3: // 返回
                    printf("[调试] 退出相册功能\n");
                    // 返回主菜单
                    show_main_menu(lcd_fd);
                    return;
            }
        }
        
        // 添加短暂延迟，确保CPU占用合理，并且幻灯片逻辑有机会执行
        usleep(10000);
    }
}

// 识别触摸的按键
char* get_pressed_button(int x, int y) {
    for (int i = 0; i < sizeof(buttons)/sizeof(buttons[0]); i++) {
        int btn_x1 = buttons[i].x;
        int btn_y1 = buttons[i].y;
        int btn_x2 = buttons[i].x + BUTTON_SIZE;
        int btn_y2 = buttons[i].y + BUTTON_SIZE;
        
        printf("[调试] 按键 %s 区域: (%d-%d, %d-%d)\n", 
               buttons[i].value, btn_x1, btn_x2, btn_y1, btn_y2);
        
        if (x >= btn_x1 && x <= btn_x2 && y >= btn_y1 && y <= btn_y2) {
            printf("[调试] 触摸点 (%d, %d) 在按键 %s 区域内\n", 
                   x, y, buttons[i].value);
            return buttons[i].value;
        }}
    printf("[调试] 触摸点 (%d, %d) 不在任何按键区域内\n", x, y);
    return NULL;
}

// 绘制颜色选择圆圈
void draw_color_circles(int lcd_fd) {
    for (int i = 0; i < COLOR_COUNT; i++) {
        // 绘制颜色圆圈
        color_to(lcd_fd, colors[i], 
                color_circles[i] - COLOR_CIRCLE_SIZE/2, 
                COLOR_CIRCLE_Y - COLOR_CIRCLE_SIZE/2, 
                COLOR_CIRCLE_SIZE, 
                COLOR_CIRCLE_SIZE);
        
        // 如果是当前选中的颜色，绘制一个白色边框
        if (colors[i] == current_color) {
            color_to(lcd_fd, 0xFFFFFF, 
                    color_circles[i] - COLOR_CIRCLE_SIZE/2, 
                    COLOR_CIRCLE_Y - COLOR_CIRCLE_SIZE/2, 
                    COLOR_CIRCLE_SIZE, 
                    4);
            color_to(lcd_fd, 0xFFFFFF, 
                    color_circles[i] - COLOR_CIRCLE_SIZE/2, 
                    COLOR_CIRCLE_Y - COLOR_CIRCLE_SIZE/2, 
                    4, 
                    COLOR_CIRCLE_SIZE);
            color_to(lcd_fd, 0xFFFFFF, 
                    color_circles[i] + COLOR_CIRCLE_SIZE/2 - 4, 
                    COLOR_CIRCLE_Y - COLOR_CIRCLE_SIZE/2, 
                    4, 
                    COLOR_CIRCLE_SIZE);
            color_to(lcd_fd, 0xFFFFFF, 
                    color_circles[i] - COLOR_CIRCLE_SIZE/2, 
                    COLOR_CIRCLE_Y + COLOR_CIRCLE_SIZE/2 - 4, 
                    COLOR_CIRCLE_SIZE, 
                    4);
        }
    }
}

// 绘制画板返回按钮
void draw_drawing_back_button(int lcd_fd) {
    // 绘制返回按钮背景
    color_to(lcd_fd, 0xCCCCCC, 
            DRAWING_BACK_BUTTON_X, 
            DRAWING_BACK_BUTTON_Y, 
            DRAWING_BACK_BUTTON_WIDTH, 
            DRAWING_BACK_BUTTON_HEIGHT);
    
    // 绘制按钮边框
    color_to(lcd_fd, 0x000000, 
            DRAWING_BACK_BUTTON_X, 
            DRAWING_BACK_BUTTON_Y, 
            DRAWING_BACK_BUTTON_WIDTH, 
            2);
    color_to(lcd_fd, 0x000000, 
            DRAWING_BACK_BUTTON_X, 
            DRAWING_BACK_BUTTON_Y, 
            2, 
            DRAWING_BACK_BUTTON_HEIGHT);
    color_to(lcd_fd, 0x000000, 
            DRAWING_BACK_BUTTON_X + DRAWING_BACK_BUTTON_WIDTH - 2, 
            DRAWING_BACK_BUTTON_Y, 
            2, 
            DRAWING_BACK_BUTTON_HEIGHT);
    color_to(lcd_fd, 0x000000, 
            DRAWING_BACK_BUTTON_X, 
            DRAWING_BACK_BUTTON_Y + DRAWING_BACK_BUTTON_HEIGHT - 2, 
            DRAWING_BACK_BUTTON_WIDTH, 
            2);
    
    // 绘制返回文字
    int text_x = DRAWING_BACK_BUTTON_X + DRAWING_BACK_BUTTON_WIDTH/2 - 20;
    int text_y = DRAWING_BACK_BUTTON_Y + DRAWING_BACK_BUTTON_HEIGHT/2 - 5;
    draw_string(lcd_fd, "Back", text_x, text_y, 0x000000);
}

// 显示画板界面
void show_drawing_screen(int lcd_fd) {
    // 清空屏幕为白色
    color_to(lcd_fd, 0xFFFFFF, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    
    // 绘制颜色选择圆圈
    draw_color_circles(lcd_fd);
    
    // 绘制返回按钮
    draw_drawing_back_button(lcd_fd);
    
    printf("[调试] 画板界面已显示\n");
}

// 检查是否点击了颜色选择按钮
int check_color_selection(int x, int y) {
    for (int i = 0; i < COLOR_COUNT; i++) {
        int circle_left = color_circles[i] - COLOR_CIRCLE_SIZE/2;
        int circle_right = color_circles[i] + COLOR_CIRCLE_SIZE/2;
        int circle_top = COLOR_CIRCLE_Y - COLOR_CIRCLE_SIZE/2;
        int circle_bottom = COLOR_CIRCLE_Y + COLOR_CIRCLE_SIZE/2;
        
        if (x >= circle_left && x <= circle_right && y >= circle_top && y <= circle_bottom) {
            return i;  // 返回选中的颜色索引
        }
    }
    return -1;  // 没有点击颜色选择按钮
}

// 检查是否点击了返回按钮
int check_drawing_back_button(int x, int y) {
    if (x >= DRAWING_BACK_BUTTON_X && 
        x <= DRAWING_BACK_BUTTON_X + DRAWING_BACK_BUTTON_WIDTH && 
        y >= DRAWING_BACK_BUTTON_Y && 
        y <= DRAWING_BACK_BUTTON_Y + DRAWING_BACK_BUTTON_HEIGHT) {
        return 1;  // 点击了返回按钮
    }
    return 0;  // 没有点击返回按钮
}

// 画板功能主函数 - 升级版（支持实时滑动识别）
void drawing_board(int lcd_fd) {
    // 初始化画板状态
    current_color = 0xFFFF00;  // 默认黄色
    is_drawing = 0;
    last_x = -1;
    last_y = -1;
    
    // 显示画板界面
    show_drawing_screen(lcd_fd);
    printf("[调试] 进入画板功能 - 支持实时滑动识别\n");
    printf("[调试] 操作说明：\n");
    printf("[调试] - 点击：绘制点\n");
    printf("[调试] - 左右滑动：切换颜色\n");
    printf("[调试] - 上下滑动：调整画笔粗细\n");
    
    TouchEventType event;
    int x, y, delta_x, delta_y;
    int brush_size = 2;  // 画笔粗细
    
    while (1) {
        // 使用新的实时滑动识别函数
        if (get_swipe_event(&event, &x, &y, &delta_x, &delta_y)) {
            
            // 触摸坐标边界检查
            if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
                continue;
            }
            
            // 检查是否点击了颜色选择按钮
            int selected_color = check_color_selection(x, y);
            if (selected_color != -1) {
                printf("[调试] 选择颜色: %d (0x%06X)\n", selected_color, colors[selected_color]);
                current_color = colors[selected_color];
                draw_color_circles(lcd_fd);  // 重新绘制颜色圆圈，更新选中状态
                usleep(200000);
                continue;
            }
            
            // 检查是否点击了返回按钮
            if (check_drawing_back_button(x, y)) {
                printf("[调试] 点击返回按钮\n");
                // 按钮按下视觉反馈
                color_to(lcd_fd, 0xFF3333, 
                        DRAWING_BACK_BUTTON_X, 
                        DRAWING_BACK_BUTTON_Y, 
                        DRAWING_BACK_BUTTON_WIDTH, 
                        DRAWING_BACK_BUTTON_HEIGHT);
                
                // 重新绘制按钮文字
                int text_x = DRAWING_BACK_BUTTON_X + DRAWING_BACK_BUTTON_WIDTH/2 - 20;
                int text_y = DRAWING_BACK_BUTTON_Y + DRAWING_BACK_BUTTON_HEIGHT/2 - 5;
                draw_string(lcd_fd, "Back", text_x, text_y, 0x000000);
                
                usleep(200000);
                
                // 返回主菜单
                show_main_menu(lcd_fd);
                printf("[调试] 退出画板功能\n");
                return;
            }
            
            // 检查是否在绘图区域（排除颜色选择和返回按钮区域）
            int drawing_area_top = COLOR_CIRCLE_Y + COLOR_CIRCLE_SIZE/2;
            int drawing_area_bottom = DRAWING_BACK_BUTTON_Y - 10;
            
            // 如果在绘图区域外，重置绘图状态
            if (!(y > drawing_area_top && y < drawing_area_bottom)) {
                if (is_drawing) {
                    is_drawing = 0;
                    last_x = -1;
                    last_y = -1;
                }
                continue;
            }
            
            // 根据触摸事件类型处理
            switch (event) {
                case TOUCH_TAP:
                    // 点击：绘制点
                    printf("[调试] 点击！坐标: (%d, %d) - 绘制点\n", x, y);
                    color_to(lcd_fd, current_color, x-2, y-2, 4, 4);
                    break;
                    
                case TOUCH_SWIPE_LEFT:
                    // 左滑：切换到下一种颜色
                    printf("[调试] 左滑！偏移: (%d, %d) - 切换颜色\n", delta_x, delta_y);
                    for (int i = 0; i < COLOR_COUNT; i++) {
                        if (colors[i] == current_color) {
                            current_color = colors[(i + 1) % COLOR_COUNT];
                            printf("[调试] 当前颜色: 0x%06X\n", current_color);
                            draw_color_circles(lcd_fd);
                            break;
                        }
                    }
                    usleep(200000);  // 防止颜色切换过快
                    break;
                    
                case TOUCH_SWIPE_RIGHT:
                    // 右滑：切换到上一种颜色
                    printf("[调试] 右滑！偏移: (%d, %d) - 切换颜色\n", delta_x, delta_y);
                    for (int i = 0; i < COLOR_COUNT; i++) {
                        if (colors[i] == current_color) {
                            current_color = colors[(i - 1 + COLOR_COUNT) % COLOR_COUNT];
                            printf("[调试] 当前颜色: 0x%06X\n", current_color);
                            draw_color_circles(lcd_fd);
                            break;
                        }
                    }
                    usleep(200000);  // 防止颜色切换过快
                    break;
                    
                case TOUCH_SWIPE_UP:
                    // 上滑：画笔变细
                    printf("[调试] 上滑！偏移: (%d, %d) - 画笔变细\n", delta_x, delta_y);
                    if (brush_size > 1) {
                        brush_size--;
                        printf("[调试] 当前画笔粗细: %d\n", brush_size);
                    }
                    usleep(200000);
                    break;
                    
                case TOUCH_SWIPE_DOWN:
                    // 下滑：画笔变粗
                    printf("[调试] 下滑！偏移: (%d, %d) - 画笔变粗\n", delta_x, delta_y);
                    if (brush_size < 10) {
                        brush_size++;
                        printf("[调试] 当前画笔粗细: %d\n", brush_size);
                    }
                    usleep(200000);
                    break;
                    
                case TOUCH_MOVE:
                    // 移动：实时绘制路径
                    if (!is_drawing) {
                        is_drawing = 1;
                        last_x = x;
                        last_y = y;
                        printf("[调试] 开始绘图，坐标: (%d, %d)\n", x, y);
                    } else {
                        // 绘制线段连接到上一个点
                        draw_line(last_x, last_y, x, y, current_color, brush_size);
                        last_x = x;
                        last_y = y;
                    }
                    break;
                    
                default:
                    break;
            }
        }
        
        // 添加短暂延迟，减少CPU占用
        usleep(10000);  // 10ms延时
    }
}

// 绘制线条的辅助函数
void draw_line(int x1, int y1, int x2, int y2, int color, int brush_size) {
    // 使用Bresenham算法绘制直线
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    int e2;
    
    int x = x1;
    int y = y1;
    
    while (1) {
        // 绘制点（使用画笔粗细）
        int size = brush_size * 2;
        color_to(0, color, x - size/2, y - size/2, size, size);
        
        if (x == x2 && y == y2) break;
        
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

// 密码锁功能函数
int password_lock() {
    int lcd_fd = lcd_open();
    if (lcd_fd == -1) {
        printf("[调试] 无法打开屏幕\n");
        return -1;
    }
    
    // 显示密码输入界面
    show_password_screen(lcd_fd);
    printf("[调试] 密码锁界面已显示\n");
    printf("[调试] 屏幕分辨率: %dx%d\n", SCREEN_WIDTH, SCREEN_HEIGHT);
    
    char input_password[PASSWORD_LENGTH + 1] = {0};
    int input_index = 0;
    
    while (1) {
        int x, y;
        get_xy(&x, &y);
        
        // 触摸坐标边界检查
        if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
            printf("[调试] 触摸坐标超出屏幕范围: (%d, %d)\n", x, y);
            continue;
        }
        
        printf("[调试] 触摸坐标: (%d, %d)\n", x, y);
        
        char* pressed = get_pressed_button(x, y);
        if (pressed != NULL) {
            printf("[调试] 按下按键: %s\n", pressed);
            
            // 找到被按下的按键索引
            int btn_index = -1;
            for (int i = 0; i < sizeof(buttons)/sizeof(buttons[0]); i++) {
                if (strcmp(buttons[i].value, pressed) == 0) {
                    btn_index = i;
                    break;
                }
            }
            
            // 添加按键按下的视觉反馈
            if (btn_index != -1) {
                if (btn_index == sizeof(buttons)/sizeof(buttons[0]) - 1) {
                    draw_button(lcd_fd, buttons[btn_index], 0xFF3333); // 重置按钮按下颜色
                } else {
                    draw_button(lcd_fd, buttons[btn_index], 0xAAAAAA); // 普通按键按下颜色
                }
                usleep(100000); // 短暂延迟
            }
            
            if (strcmp(pressed, "Reset") == 0) {
                // 重置密码输入
                memset(input_password, 0, sizeof(input_password));
                input_index = 0;
                show_password_screen(lcd_fd);
                printf("[调试] 密码已重置\n");
            } else if (strcmp(pressed, "*") == 0 || strcmp(pressed, "#") == 0) {
                // 功能键，暂时不处理
                printf("[调试] 功能键 %s 被按下\n", pressed);
                // 恢复按键显示
                if (btn_index != -1) {
                    show_password_screen(lcd_fd);
                }
            } else {
                // 数字键
                if (input_index < PASSWORD_LENGTH) {
                    input_password[input_index] = pressed[0];
                    input_index++;
                    input_password[input_index] = '\0';
                    
                    // 绘制输入的密码（用*表示）
                    for (int i = 0; i < input_index; i++) {
                        draw_char(lcd_fd, '*', SCREEN_WIDTH/2 - PASSWORD_LENGTH*20/2 + i*40, 105, 0x000000);
                    }
                    
                    printf("[调试] 当前输入密码: %s\n", input_password);
                    printf("[调试] 已输入 %d/%d 位\n", input_index, PASSWORD_LENGTH);
                    
                    // 恢复按键显示
                    if (btn_index != -1) {
                        show_password_screen(lcd_fd);
                        // 重新绘制已输入的密码
                        for (int i = 0; i < input_index; i++) {
                            draw_char(lcd_fd, '*', SCREEN_WIDTH/2 - PASSWORD_LENGTH*20/2 + i*40, 105, 0x000000);
                        }
                    }
                    
                    // 密码输入完成，进行验证
                    if (input_index == PASSWORD_LENGTH) {
                        printf("[调试] 密码输入完成，开始验证...\n");
                        if (strcmp(input_password, CORRECT_PASSWORD) == 0) {
                            printf("[调试] 密码正确！\n");
                            // 清空屏幕并显示成功信息
                            color_to(lcd_fd, 0x00FF00, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
                            draw_string(lcd_fd, "Password Correct!", SCREEN_WIDTH/2 - 60, 280, 0x000000);
                            sleep(1);
                            
                            // 显示主页面
                            show_main_menu(lcd_fd);
                            printf("[调试] 主页面已显示\n");
                            
                            // 进入主页面交互循环
                            while (1) {
                                int x, y;
                                get_xy(&x, &y);
                                
                                // 触摸坐标边界检查
                                if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
                                    continue;
                                }
                                
                                printf("[调试] 主页面触摸坐标: (%d, %d)\n", x, y);
                                
                                // 检查是否点击了返回按钮
                                if (x >= main_menu_buttons[MAIN_MENU_BUTTONS_COUNT-1].x && 
                                    x <= main_menu_buttons[MAIN_MENU_BUTTONS_COUNT-1].x + MAIN_BUTTON_SIZE &&
                                    y >= main_menu_buttons[MAIN_MENU_BUTTONS_COUNT-1].y && 
                                    y <= main_menu_buttons[MAIN_MENU_BUTTONS_COUNT-1].y + MAIN_BUTTON_SIZE) {
                                    printf("[调试] 点击返回按钮\n");
                                    // 点击返回按钮，返回密码输入界面
                                    show_password_screen(lcd_fd);
                                    memset(input_password, 0, sizeof(input_password));
                                    input_index = 0;
                                    break;
                                }
                                
                                // 检查其他按钮
                                for (int i = 0; i < MAIN_MENU_BUTTONS_COUNT - 1; i++) {
                                    if (x >= main_menu_buttons[i].x && 
                                        x <= main_menu_buttons[i].x + MAIN_BUTTON_SIZE &&
                                        y >= main_menu_buttons[i].y && 
                                        y <= main_menu_buttons[i].y + MAIN_BUTTON_SIZE) {
                                        printf("[调试] 点击按钮: %s\n", main_menu_buttons[i].value);
                                        
                                        // 按钮按下视觉反馈
                                        draw_main_button(lcd_fd, main_menu_buttons[i], 0xCCCCCC);
                                        usleep(100000);
                                        
                                        if (i == 0) {  // Albums按钮
                                            // 调用相册功能
                                            photo_album(lcd_fd);
                                        } else if (i == 2) {  // Drawing按钮
                                            // 调用画板功能
                                            drawing_board(lcd_fd);
                                        }
                                        
                                        // 恢复按钮显示
                                        draw_main_button(lcd_fd, main_menu_buttons[i], 0xF0F0F0);
                                        break;
                                    }
                                }
                            }
                        } else {
                            printf("[调试] 密码错误！\n");
                            // 清空屏幕并显示错误信息
                            color_to(lcd_fd, 0xFF0000, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
                            draw_string(lcd_fd, "Password Error!", SCREEN_WIDTH/2 - 50, 280, 0xFFFFFF);
                            sleep(1);
                            // 重新显示密码输入界面
                            show_password_screen(lcd_fd);
                            // 重置密码输入
                            memset(input_password, 0, sizeof(input_password));
                            input_index = 0;
                        }
                    }
                }
            }
        }
    }
    
    lcd_close(lcd_fd);
    return 0;
}

int main()
{
    printf("[调试] 密码锁程序启动\n");
    
    // 调用密码锁功能
    int result = password_lock();
    
    if (result == 0) {
        printf("[调试] 密码锁程序正常结束\n");
    } else {
        printf("[调试] 密码锁程序异常结束\n");
    }
    
    return 0;
}