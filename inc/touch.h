#ifndef _TOUCH_H_
#define _TOUCH_H_

#include <stdio.h>//标准输入输出
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>//open头文件
#include <unistd.h>//close头文件
#include <string.h>
#include <linux/input.h>//触摸屏头文件

//函数声明
//更新点击坐标
void get_xy(int *x,int *y);
//获取触摸屏事件
void get_event(int *x, int *y); 
#endif