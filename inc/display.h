#ifndef _DISPLAY_H_
#define _DISPLAY_H_

#include <stdio.h>//标准输入输出
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>//open头文件
#include <unistd.h>//close头文件
#include <string.h>
#include <sys/mman.h>//内存映射

//函数声明
//参数列表
//参数1：显示的图片路径名
//参数2：屏幕文件描述符
//参数3、4：图片出现左上角xy坐标
void show_bmp(char *bmp_name, int lcd_fd, int x0, int y0);

//打开屏幕
int lcd_open();

//关闭屏幕
void lcd_close(int lcd_fd);

//显示任意位置任意大小任意颜色
void color_to(int lcd_fd, int color, int x0, int y0,int xs, int ys);

#endif