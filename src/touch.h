#ifndef TOUCH_H
#define TOUCH_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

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

// ====== 核心函数接口 ======

/**
 * @brief 获取单次触摸的坐标和事件类型（阻塞式）
 * @param x 返回X坐标
 * @param y 返回Y坐标
 * @details 等待用户完成一次完整的触摸操作（按下->移动->松开），然后返回最终坐标和识别的事件类型
 */
void get_event(int *x, int *y);

/**
 * @brief 实时获取触摸事件信息（专为画板应用设计）
 * @param event 返回当前触摸事件类型
 * @param x 返回当前X坐标
 * @param y 返回当前Y坐标
 * @param delta_x 返回与起始点的X方向偏移
 * @param delta_y 返回与起始点的Y方向偏移
 * @return 1表示正在触摸，0表示未触摸
 * @details 非阻塞式，可实时跟踪滑动方向，适合画板应用使用
 */
int get_swipe_event(TouchEventType *event, int *x, int *y, int *delta_x, int *delta_y);

/**
 * @brief 获取实时的画板滑动方向（简化版本）
 * @return 0-无滑动，1-左滑，2-右滑，3-上滑，4-下滑，5-点击
 * @details 简化版接口，返回数字编码的滑动方向，便于switch语句处理
 */
int get_board_swipe_direction();

/**
 * @brief 实时获取当前触摸坐标（非阻塞式）
 * @param x 返回X坐标
 * @param y 返回Y坐标
 * @return 1表示正在触摸，0表示未触摸
 * @details 仅返回坐标，不进行事件类型识别
 */
int get_real_time_xy(int *x, int *y);

/**
 * @brief 关闭实时触摸设备
 * @details 程序退出时调用，清理资源
 */
void close_real_time_xy();

// ====== 辅助函数 ======

/**
 * @brief 初始化触摸状态
 * @param state 触摸状态结构体指针
 */
void init_touch_state(TouchState *state);

/**
 * @brief 设置滑动阈值
 * @param state 触摸状态结构体指针
 * @param threshold 滑动阈值（像素）
 * @details 调整滑动检测的敏感度，值越小越敏感
 */
void set_swipe_threshold(TouchState *state, int threshold);

/**
 * @brief 设置实时滑动的阈值
 * @param threshold 滑动阈值（像素）
 * @details 用于get_swipe_event()函数的阈值设置
 */
void set_real_time_swipe_threshold(int threshold);

// ====== 演示函数 ======

/**
 * @brief 画板应用完整演示
 * @details 展示如何使用滑动识别功能实现画板控制
 */
void drawing_board_demo();

/**
 * @brief 简化版画板演示
 * @details 使用简化接口的画板控制演示
 */
void simple_board_demo();

#endif // TOUCH_H