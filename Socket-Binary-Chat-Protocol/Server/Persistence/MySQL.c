/**
 * @file MySQL.c
 * @brief MySQL数据库连接管理实现文件
 * @details 实现了数据库连接的初始化和关闭功能
 */

#include <stdio.h>      
#include "MySQL.h"       // 包含MySQL连接管理头文件

/**
 * @brief 全局MySQL连接指针
 * @details 用于维护与MySQL数据库的连接，所有数据库操作都通过此指针进行
 */
MYSQL *mysql;

/**
 * @brief 连接到MySQL数据库
 * @param host 
 * @param user 
 * @param pass 
 * @param database 
 * @param port 
 * @return int 成功返回1，失败返回0
 * @details 初始化MySQL连接，建立与指定数据库的连接
 */
int MySQL_Connect(const char *host, const char *user, const char *pass, const char *database, int port)
{
    // 初始化MySQL连接结构
    mysql = mysql_init(NULL);
    
    // NULL：不使用套接字连接（使用TCP/IP连接） 0 - 默认的客户端标志
    if (mysql_real_connect(mysql, host, user, pass, database, port, NULL, 0) == 0)
    {
        return 0;
    }
    
    return 1;
}

/**
 * @brief 关闭MySQL数据库连接并释放资源
 * @return void
 * @details 关闭当前的MySQL连接，释放相关资源
 */
void MySQL_Close()
{
    mysql_close(mysql);
}
