/**
 * @file Common.h
 * @brief 通用工具函数和数据结构头文件
 * @details 定义了日期、时间结构体和一些通用工具函数
 * @author 未知
 * @date 未知
 */

#ifndef _COMMON_H
#define _COMMON_H
#include <stdio.h>   // 标准输入输出库
#include <time.h>    // 时间处理库

/**
 * @struct user_date_t
 * @brief 日期结构体
 * @details 存储年、月、日信息
 */
typedef struct {
	int year;   /**< 年份，如2023 */
	int month;  /**< 月份，1-12 */
	int day;    /**< 日期，1-31 */
} user_date_t;

/**
 * @struct user_time_t
 * @brief 时间结构体
 * @details 存储时、分、秒信息
 */
typedef struct {
	int hour;    /**< 小时，0-23 */
	int minute;  /**< 分钟，0-59 */
	int second;  /**< 秒，0-59 */
} user_time_t;

/**
 * @brief 安全的字符串输入函数
 * @param str 存储输入字符串的缓冲区指针
 * @param len 缓冲区长度
 * @return char* 成功返回str，失败返回NULL
 * @details 避免了传统gets函数的缓冲区溢出问题
 */
char *sgets(char *str, int len);

/**
 * @brief 清空输入缓冲区
 * @details 清除标准输入缓冲区中的剩余字符，防止影响后续输入
 */
void ffflush();

/**
 * @brief 比较两个日期的大小
 * @param dt1 第一个日期
 * @param dt2 第二个日期
 * @return int 相等返回0，dt1<dt2返回-1，dt1>dt2返回1
 * @details 按年、月、日的顺序比较两个日期
 */
int DateCmp(user_date_t dt1, user_date_t dt2);

/**
 * @brief 获取系统当前日期
 * @return user_date_t 当前系统日期
 * @details 从系统时间中提取年、月、日信息
 */
user_date_t DateNow();

/**
 * @brief 获取系统当前时间
 * @return user_time_t 当前系统时间
 * @details 从系统时间中提取时、分、秒信息
 */
user_time_t TimeNow();

#endif /* _COMMON_H */
