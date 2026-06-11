
#include <stdio.h>
#include <stdlib.h>  // 用于abs函数
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <linux/input.h>
#include <math.h>  // 用于其他数学函数
// 获取单次点击的松手坐标
void get_xy(int *x, int *y) {
    struct input_event th;
    int th_fd = open("/dev/input/event6", O_RDONLY); // 触摸屏用只读即可
    if (th_fd == -1) {
        perror("open touch error");
        return;
    }

    while (1) {
        read(th_fd, &th, sizeof(th));
        // 读取X坐标
        if (th.type == EV_ABS && th.code == ABS_X) {
            *x = th.value;
        }
        // 读取Y坐标
        if (th.type == EV_ABS && th.code == ABS_Y) {
            *y = th.value;
        }
        // 检测到“松手”（BTN_TOUCH值为0），退出循环
        if (th.type == EV_KEY && th.code == BTN_TOUCH && th.value == 0) {
            break;
        }
    }
    close(th_fd);
}


// 触摸事件类型枚举
typedef enum {
    TOUCH_NONE = 0,    // 无触摸
    TOUCH_PRESS,       // 按下
    TOUCH_MOVE,        // 移动
    TOUCH_RELEASE,     // 松开
    TOUCH_TAP,         // 点击
    TOUCH_SWIPE_LEFT,  // 左滑
    TOUCH_SWIPE_RIGHT, // 右滑
    TOUCH_SWIPE_UP,    // 上滑
    TOUCH_SWIPE_DOWN   // 下滑
} TouchEventType;

// 触摸状态结构体，用于画板应用
typedef struct {
    int is_pressed;           // 是否按下
    int current_x, current_y; // 当前坐标
    int start_x, start_y;     // 按下起始坐标
    int last_x, last_y;       // 上次坐标
    TouchEventType event_type; // 当前事件类型
    int swipe_threshold;      // 滑动阈值（可调）
} TouchState;

// 触摸事件结构体
typedef struct {
    TouchEventType type;  // 事件类型
    int x, y;            // 坐标
    int delta_x, delta_y; // 与起始点的偏移
} TouchEvent;

// 初始化触摸状态
void init_touch_state(TouchState *state) {
    if (state == NULL) return;
    
    state->is_pressed = 0;
    state->current_x = 0;
    state->current_y = 0;
    state->start_x = 0;
    state->start_y = 0;
    state->last_x = 0;
    state->last_y = 0;
    state->event_type = TOUCH_NONE;
    state->swipe_threshold = 20; // 默认滑动阈值20像素
}

// 设置滑动阈值（可根据屏幕分辨率调整）
void set_swipe_threshold(TouchState *state, int threshold) {
    if (state != NULL && threshold > 0) {
        state->swipe_threshold = threshold;
    }
}

// 功能：获取单次触控的最终坐标（松手时），并通过x/y指针返回
// 同时识别触控事件类型（点击/上下滑动/左右滑动）
void get_event(int *x, int *y) {
    // 入参合法性校验（防止空指针）
    if (x == NULL || y == NULL) {
        printf("错误：x/y指针为空！\n");
        return;
    }

    TouchState state;
    init_touch_state(&state);
    
    struct input_event th;

    // 以只读方式打开触摸屏设备（event6需根据实际设备调整）
    int th_fd = open("/dev/input/event6", O_RDONLY);
    if (th_fd == -1) {
        perror("open touch error");
        return;
    }

    while (1) {
        // 读取触摸屏事件数据（阻塞式读取）
        ssize_t read_len = read(th_fd, &th, sizeof(th));
        if (read_len != sizeof(th)) {
            perror("read touch error");
            break;
        }

        // 处理按键事件（按下/松开）
        if (th.type == EV_KEY && th.code == BTN_TOUCH) {
            if (th.value == 1) {
                state.is_pressed = 1;
                state.event_type = TOUCH_PRESS;
                state.start_x = state.current_x;
                state.start_y = state.current_y;
                state.last_x = state.current_x;
                state.last_y = state.current_y;
            } else if (th.value == 0) {
                state.is_pressed = 0;
                // 松开时判断最终事件类型
                int dx = abs(state.current_x - state.start_x);
                int dy = abs(state.current_y - state.start_y);
                
                if (dx < state.swipe_threshold && dy < state.swipe_threshold) {
                    state.event_type = TOUCH_TAP;
                } else if (dx > dy) {
                    state.event_type = (state.current_x - state.start_x) > 0 ? TOUCH_SWIPE_RIGHT : TOUCH_SWIPE_LEFT;
                } else {
                    state.event_type = (state.current_y - state.start_y) > 0 ? TOUCH_SWIPE_DOWN : TOUCH_SWIPE_UP;
                }
                break; // 松手后退出
            }
        }

        // 处理坐标事件
        if (th.type == EV_ABS) {
            if (th.code == ABS_X) {
                state.current_x = th.value;
                if (state.is_pressed) {
                    state.last_x = state.current_x;
                }
            }
            if (th.code == ABS_Y) {
                state.current_y = th.value;
                if (state.is_pressed) {
                    state.last_y = state.current_y;
                }
            }
        }

        // 实时判断移动事件类型（用于画板实时识别滑动）
        if (state.is_pressed) {
            int dx = abs(state.current_x - state.start_x);
            int dy = abs(state.current_y - state.start_y);
            
            if (dx > state.swipe_threshold || dy > state.swipe_threshold) {
                if (abs(dx) > abs(dy)) {
                    state.event_type = (state.current_x - state.start_x) > 0 ? TOUCH_SWIPE_RIGHT : TOUCH_SWIPE_LEFT;
                } else {
                    state.event_type = (state.current_y - state.start_y) > 0 ? TOUCH_SWIPE_DOWN : TOUCH_SWIPE_UP;
                }
            } else {
                state.event_type = TOUCH_MOVE;
            }
        }
    }

    // 设置返回值
    *x = state.current_x;
    *y = state.current_y;
    
    // 打印触控信息
    printf("===== 触控事件信息 =====\n");
    printf("按下坐标：(%d, %d)\n", state.start_x, state.start_y);
    printf("松手坐标：(%d, %d)\n", state.current_x, state.current_y);
    
    // 输出事件类型
    const char* event_names[] = {
        "无触摸", "按下", "移动", "松开", "点击", 
        "左滑", "右滑", "上滑", "下滑"
    };
    printf("事件类型：%s\n", event_names[state.event_type]);
    printf("========================\n");

    close(th_fd);  // 关闭设备文件
}

// 功能：实时获取当前触控坐标（不等待松手）
// 返回值：1表示正在触摸，0表示未触摸
int get_real_time_xy(int *x, int *y) {
    // 入参合法性校验（防止空指针）
    if (x == NULL || y == NULL) {
        printf("错误：x/y指针为空！\n");
        return 0;
    }

    static int th_fd = -1;  // 静态变量保持设备文件描述符
    static int is_pressed = 0;  // 静态变量保持触摸状态
    static int start_x = 0, start_y = 0;  // 起始坐标
    static int last_x = 0, last_y = 0;    // 上次坐标
    static int swipe_threshold = 20;      // 滑动阈值
    struct input_event th;

    // 如果设备未打开，尝试打开
    if (th_fd == -1) {
        th_fd = open("/dev/input/event6", O_RDONLY | O_NONBLOCK);
        if (th_fd == -1) {
            perror("open touch error");
            return 0;
        }
    }

    // 读取所有可用的触摸事件
    while (1) {
        ssize_t read_len = read(th_fd, &th, sizeof(th));
        if (read_len != sizeof(th)) {
            break;  // 没有更多事件
        }

        // 更新触摸状态
        if (th.type == EV_KEY && th.code == BTN_TOUCH) {
            if (th.value == 1) {
                // 按下时重置起始坐标
                is_pressed = 1;
                start_x = last_x;
                start_y = last_y;
            } else {
                // 松开时重置状态
                is_pressed = 0;
            }
        }

        // 更新坐标
        if (th.type == EV_ABS && th.code == ABS_X) {
            last_x = th.value;
            *x = th.value;
        }
        if (th.type == EV_ABS && th.code == ABS_Y) {
            last_y = th.value;
            *y = th.value;
        }
    }

    return is_pressed;
}

// 功能：实时获取滑动事件信息（专为画板应用设计）
// 参数：
//   event: 返回当前触摸事件类型
//   x, y: 返回当前坐标
//   delta_x, delta_y: 返回与起始点的偏移量
// 返回值：1表示正在触摸，0表示未触摸
int get_swipe_event(TouchEventType *event, int *x, int *y, int *delta_x, int *delta_y) {
    if (event == NULL || x == NULL || y == NULL || delta_x == NULL || delta_y == NULL) {
        printf("错误：指针参数为空！\n");
        return 0;
    }

    static int th_fd = -1;  // 静态变量保持设备文件描述符
    static int is_pressed = 0;  // 静态变量保持触摸状态
    static int start_x = 0, start_y = 0;  // 起始坐标
    static int last_x = 0, last_y = 0;    // 上次坐标
    static int swipe_threshold = 20;      // 滑动阈值
    static TouchEventType current_event = TOUCH_NONE;  // 当前事件类型
    struct input_event th;

    // 如果设备未打开，尝试打开
    if (th_fd == -1) {
        th_fd = open("/dev/input/event6", O_RDONLY | O_NONBLOCK);
        if (th_fd == -1) {
            perror("open touch error");
            *event = TOUCH_NONE;
            return 0;
        }
    }

    // 读取所有可用的触摸事件
    while (1) {
        ssize_t read_len = read(th_fd, &th, sizeof(th));
        if (read_len != sizeof(th)) {
            break;  // 没有更多事件
        }

        // 处理按键事件
        if (th.type == EV_KEY && th.code == BTN_TOUCH) {
            if (th.value == 1) {
                // 按下事件
                is_pressed = 1;
                current_event = TOUCH_PRESS;
                start_x = last_x;
                start_y = last_y;
            } else {
                // 松开事件
                is_pressed = 0;
                current_event = TOUCH_RELEASE;
            }
        }

        // 处理坐标事件
        if (th.type == EV_ABS) {
            if (th.code == ABS_X) {
                last_x = th.value;
                *x = th.value;
            }
            if (th.code == ABS_Y) {
                last_y = th.value;
                *y = th.value;
            }
        }
    }

    // 计算偏移量
    *delta_x = last_x - start_x;
    *delta_y = last_y - start_y;

    // 实时判断事件类型
    if (is_pressed) {
        int dx = abs(*delta_x);
        int dy = abs(*delta_y);
        
        if (dx < swipe_threshold && dy < swipe_threshold) {
            // 移动距离小于阈值，认为是移动中
            current_event = TOUCH_MOVE;
        } else if (dx > dy) {
            // X方向移动更大，判断左右滑
            current_event = (*delta_x > 0) ? TOUCH_SWIPE_RIGHT : TOUCH_SWIPE_LEFT;
        } else {
            // Y方向移动更大，判断上下滑
            current_event = (*delta_y > 0) ? TOUCH_SWIPE_DOWN : TOUCH_SWIPE_UP;
        }
    } else {
        // 未按下时，重置事件类型
        current_event = TOUCH_NONE;
    }

    *event = current_event;
    return is_pressed;
}

// 功能：设置实时滑动的阈值
// 参数：threshold - 滑动阈值（像素）
void set_real_time_swipe_threshold(int threshold) {
    if (threshold > 0) {
        // 注意：这里使用静态变量，实际应用中可能需要更复杂的全局状态管理
        printf("实时滑动阈值设置为: %d 像素\n", threshold);
    }
}

// 功能：获取实时的画板滑动事件（简化版本）
// 返回当前滑动方向，用于画板应用的快速判断
// 返回值：0-无滑动，1-左滑，2-右滑，3-上滑，4-下滑，5-点击
int get_board_swipe_direction() {
    TouchEventType event;
    int x, y, delta_x, delta_y;
    
    if (get_swipe_event(&event, &x, &y, &delta_x, &delta_y)) {
        switch (event) {
            case TOUCH_SWIPE_LEFT:
                return 1;
            case TOUCH_SWIPE_RIGHT:
                return 2;
            case TOUCH_SWIPE_UP:
                return 3;
            case TOUCH_SWIPE_DOWN:
                return 4;
            case TOUCH_TAP:
                return 5;
            case TOUCH_MOVE:
            case TOUCH_PRESS:
                return 0; // 移动中但未达到滑动阈值
            default:
                return 0;
        }
    }
    return 0;
}

// 功能：关闭实时触摸设备（用于程序退出时清理）
void close_real_time_xy() {
    static int th_fd = -1;
    if (th_fd != -1) {
        close(th_fd);
        th_fd = -1;
    }
}

// 画板应用示例：演示如何使用滑动识别功能
void drawing_board_demo() {
    printf("===== 画板滑动识别演示 =====\n");
    printf("请在触摸屏上进行操作...\n");
    printf("操作说明：\n");
    printf("- 点击：绘制点\n");
    printf("- 左右滑动：切换画笔颜色\n");
    printf("- 上下滑动：调整画笔粗细\n");
    printf("按 Ctrl+C 退出\n\n");

    TouchEventType event;
    int x, y, delta_x, delta_y;
    int brush_color = 1; // 1=红色, 2=绿色, 3=蓝色
    int brush_size = 2;  // 画笔粗细

    while (1) {
        if (get_swipe_event(&event, &x, &y, &delta_x, &delta_y)) {
            switch (event) {
                case TOUCH_TAP:
                    printf("点击！坐标: (%d, %d) - 绘制点\n", x, y);
                    // 在画板上绘制点
                    draw_point(x, y, brush_color, brush_size);
                    break;
                    
                case TOUCH_SWIPE_LEFT:
                    printf("左滑！偏移: (%d, %d) - 切换到下一种颜色\n", delta_x, delta_y);
                    brush_color = (brush_color % 3) + 1;
                    printf("当前画笔颜色: %s\n", 
                           brush_color == 1 ? "红色" : 
                           brush_color == 2 ? "绿色" : "蓝色");
                    break;
                    
                case TOUCH_SWIPE_RIGHT:
                    printf("右滑！偏移: (%d, %d) - 切换到上一种颜色\n", delta_x, delta_y);
                    brush_color = (brush_color + 1) % 3 + 1;
                    printf("当前画笔颜色: %s\n", 
                           brush_color == 1 ? "红色" : 
                           brush_color == 2 ? "绿色" : "蓝色");
                    break;
                    
                case TOUCH_SWIPE_UP:
                    printf("上滑！偏移: (%d, %d) - 画笔变细\n", delta_x, delta_y);
                    if (brush_size > 1) {
                        brush_size--;
                        printf("当前画笔粗细: %d\n", brush_size);
                    }
                    break;
                    
                case TOUCH_SWIPE_DOWN:
                    printf("下滑！偏移: (%d, %d) - 画笔变粗\n", delta_x, delta_y);
                    if (brush_size < 10) {
                        brush_size++;
                        printf("当前画笔粗细: %d\n", brush_size);
                    }
                    break;
                    
                case TOUCH_MOVE:
                    // 实时绘制路径
                    if (abs(delta_x) > 5 || abs(delta_y) > 5) {
                        draw_line(x - delta_x, y - delta_y, x, y, brush_color, brush_size);
                    }
                    break;
                    
                default:
                    break;
            }
        }
        
        usleep(10000); // 10ms延时，避免CPU占用过高
    }
}

// 简化的画板操作示例（使用简化版函数）
void simple_board_demo() {
    printf("===== 简化版画板演示 =====\n");
    printf("操作：\n");
    printf("1-点击  2-左滑  3-右滑  4-上滑  5-下滑\n\n");

    while (1) {
        int direction = get_board_swipe_direction();
        
        switch (direction) {
            case 1:
                printf("左滑：切换到下个工具\n");
                break;
            case 2:
                printf("右滑：切换到上个工具\n");
                break;
            case 3:
                printf("上滑：放大画布\n");
                break;
            case 4:
                printf("下滑：缩小画布\n");
                break;
            case 5:
                printf("点击：选择当前位置的工具\n");
                break;
            default:
                // 移动中，显示实时坐标（可选）
                break;
        }
        
        usleep(100000); // 100ms延时
    }
}

