/**
 * @file MySQL.h
 * @brief MySQL数据库连接管理头文件
 * @details 提供了数据库连接的初始化和关闭功能
 * @author 未知
 * @date 未知
 */

#ifndef _MYSQL_H
#define _MYSQL_H

#include <mysql/mysql.h>   // MySQL C API头文件

/**
 * @brief 连接到MySQL数据库
 * @param host 数据库服务器主机地址
 * @param user 数据库用户名
 * @param pass 数据库密码
 * @param database 数据库名称
 * @param port 数据库端口
 * @return int 成功返回1，失败返回0
 * @details 初始化MySQL连接，建立与指定数据库的连接
 */
int MySQL_Connect(const char *host, const char *user, const char *pass, const char *database, const int port);

/**
 * @brief 关闭MySQL数据库连接并释放资源
 * @return void
 * @details 关闭当前的MySQL连接，释放相关资源
 */
void MySQL_Close();

#endif /* _MYSQL_H */
