/**
 * @file Common.c
 * @brief 通用工具函数实现文件
 * @details 实现了日期、时间处理和输入输出相关的通用工具函数
 */

#include <stdio.h>      // 标准输入输出库
#include <string.h>     // 字符串处理函数
#include <stdlib.h>     // 标准库，提供内存分配等功能
#include "./Common.h"   // 包含通用工具函数头文件

/**
 * @brief 安全的字符串输入函数
 * @param str 存储输入字符串的缓冲区指针
 * @param len 缓冲区长度
 * @return char* 成功返回str，失败返回NULL
 * @details 替代不安全的gets函数，使用fgets读取输入并自动处理换行符
 */
char *sgets(char *str, int len) {
	fgets(str, len, stdin);  // 使用fgets安全读取输入
	if (str[strlen(str) - 1] == '\n') {
		str[strlen(str) - 1] = '\0';  // 移除末尾的换行符
	}
	return str;  // 返回输入的字符串
}

/**
 * @brief 清空输入缓冲区
 * @details 清除标准输入缓冲区中的剩余字符，防止影响后续输入操作
 */
void ffflush() {
	char ch;
	// 循环读取缓冲区中的字符，直到遇到换行符或文件结束符
	while ((ch = getchar()) != '\n' && ch != EOF) {
		// printf("(%x)", ch);  // 调试时可打印清除的字符
	}
}

/* 以下代码来源于TTMS系统 */

/**
 * @brief 比较两个日期的大小
 * @param dt1 第一个日期
 * @param dt2 第二个日期
 * @return int 相等返回0，dt1<dt2返回-1，dt1>dt2返回1
 * @details 按年、月、日的顺序比较两个日期
 */
int DateCmp(user_date_t dt1, user_date_t dt2) {
	if (dt1.year < dt2.year)
		return -1;
	else if (dt1.year == dt2.year && dt1.month < dt2.month)
		return -1;
	else if (dt1.year == dt2.year && dt1.month == dt2.month && dt1.day < dt2.day)
		return -1;
	else if (dt1.year == dt2.year && dt1.month == dt2.month
			&& dt1.day == dt2.day)
		return 0;  // 日期相等
	else
		return 1;  // dt1 > dt2
}

/**
 * @brief 获取系统当前日期
 * @return user_date_t 当前系统日期
 * @details 从系统时间中提取年、月、日信息，转换为自定义日期结构体返回
 */
user_date_t DateNow() {
	user_date_t curDate;      // 存储当前日期的结构体
	time_t now;               // 时间戳类型
	struct tm *timeNow;       // 指向tm结构体的指针，用于存储分解后的时间
	
	time(&now);               // 获取当前时间戳
	timeNow = localtime(&now);  // 将时间戳转换为本地时间
	
	curDate.year = timeNow->tm_year + 1900;  // tm_year是从1900年开始的年数，需要+1900
	curDate.month = timeNow->tm_mon + 1;      // tm_mon是0-11，需要+1
	curDate.day = timeNow->tm_mday;           // tm_mday是1-31，直接使用

	return curDate;  // 返回当前日期
}

/**
 * @brief 获取系统当前时间
 * @return user_time_t 当前系统时间
 * @details 从系统时间中提取时、分、秒信息，转换为自定义时间结构体返回
 */
user_time_t TimeNow() {
	user_time_t curTime;      // 存储当前时间的结构体
	time_t now;               // 时间戳类型
	struct tm *timeNow;       // 指向tm结构体的指针，用于存储分解后的时间
	
	time(&now);               // 获取当前时间戳
	timeNow = localtime(&now);  // 将时间戳转换为本地时间
	
	curTime.hour = timeNow->tm_hour;     // tm_hour是0-23，直接使用
	curTime.minute = timeNow->tm_min;     // tm_min是0-59，直接使用
	curTime.second = timeNow->tm_sec;     // tm_sec是0-59，直接使用
	
	return curTime;  // 返回当前时间
}
