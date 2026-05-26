/**
 * @file Account_Persist.c
 * @brief 账户持久化操作实现文件
 * @details 实现了账户信息的数据库操作，包括用户注册、登录验证、在线状态更新等功能
 */

#include <stdio.h>      // 标准输入输出库
#include <string.h>     // 字符串处理函数
#include <stdlib.h>     // 标准库，提供内存分配等功能
#include "Account_Persist.h"   // 包含账户持久化头文件
#include "MySQL.h"       // 包含MySQL连接管理头文件
#include "../Service/Friends_Srv.h"  // 包含好友服务头文件

extern MYSQL *mysql;  // 外部声明MySQL连接指针

/**
 * @brief 修改用户的在线状态
 * @param uid 用户ID
 * @param is_online 在线状态，1表示在线，0表示离线
 * @return int 成功返回1，失败返回0
 * @details 更新数据库中用户的在线状态字段
 */
int Account_Perst_ChIsOnline(int uid, int is_online)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建UPDATE SQL语句，更新用户在线状态
    sprintf(SQL, "UPDATE account SET is_online = '%d' WHERE uid = '%d'", is_online, uid);
    
    // 执行SQL语句
    // MySQL 连接句柄 要执行的 SQL 语句字符串 SQL 语句的长度（字节数）
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql)); 
        return 0;  
    }
    
    return 1;  
}

/**
 * @brief 检测用户名是否存在
 * @param name 用户名
 * @return int 如果存在返回用户ID，否则返回0
 * @details 查询数据库中是否存在指定用户名
 */
int Account_Perst_IsUserName(const char *name)
{
    char SQL[100];  
    MYSQL_RES *res;  // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的一行数据
    int rtn = 0;  // 返回值，默认为0（不存在）
    
    // 构建SELECT SQL语句，查询指定用户名的UID
    sprintf(SQL, "SELECT uid FROM account WHERE `name` = '%s'", name);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        return 0;  
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 获取结果集中的第一行
    row = mysql_fetch_row(res);
    if (row)  // 如果存在结果
        rtn = atoi(row[0]);  // 将字符串转换为整数UID
    
    mysql_free_result(res);  // 释放结果集内存
    return rtn;  // 返回用户ID或0
}

/**
 * @brief 添加新用户到数据库
 * @param name 用户名
 * @param sex 性别，1表示男，0表示女
 * @param password 用户密码
 * @return int 成功返回1，失败返回0
 * @details 将新用户信息插入到数据库中，使用MD5加密密码
 */
int Account_Perst_AddUser(const char *name, int sex, const char *password)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建INSERT SQL语句，插入新用户记录，使用MD5加密密码
    sprintf(SQL, "INSERT INTO account VALUES (NULL , '%s' ,'%d' , 0 , md5('%s'))", name, sex, password);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 验证用户ID和密码是否匹配
 * @param uid 用户ID
 * @param password 用户密码
 * @return int 匹配返回1，不匹配返回0
 * @details 检查数据库中指定用户ID的密码是否与输入密码一致，使用MD5加密比较
 */
int Account_Perst_MatchUserAndPassword(int uid, const char *password)
{
    char SQL[100];  // SQL语句缓冲区
    MYSQL_RES *res;  // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的一行数据
    int rtn;  // 返回值
    
    // 构建SELECT SQL语句，查询匹配的用户记录
    sprintf(SQL, "SELECT * FROM account WHERE (uid = '%d' AND password = md5('%s'))", uid, password);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        return 0;  // 执行失败返回0
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 获取结果集中的第一行
    row = mysql_fetch_row(res);
    if (row)  // 如果存在匹配记录
        rtn = 1;  // 返回1表示匹配
    else
        rtn = 0;  // 返回0表示不匹配
    
    mysql_free_result(res);  // 释放结果集内存
    return rtn;  // 返回匹配结果
}

/**
 * @brief 根据用户ID获取用户名
 * @param uid 用户ID
 * @return char* 成功返回用户名字符串，失败返回NULL
 * @details 从数据库中查询指定用户ID对应的用户名，返回动态分配的字符串
 */
char *Account_Perst_GetUserNameFromUid(int uid)
{
    MYSQL_RES *res;  // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的一行数据
    char *rtn = NULL;  // 返回值，默认为NULL
    char SQL[100];  // SQL语句缓冲区
    
    // 构建SELECT SQL语句，查询指定UID的用户名
    sprintf(SQL, "SELECT name FROM account WHERE uid = '%d'", uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return NULL;  // 失败返回NULL
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 获取结果集中的第一行
    row = mysql_fetch_row(res);
    if (row)  // 如果存在结果
    {
        rtn = (char *)malloc(sizeof(char) * 30);  // 分配内存
        strcpy(rtn, row[0]);  // 复制用户名字符串
    }
    
    mysql_free_result(res);  // 释放结果集内存
    return rtn;  // 返回用户名或NULL
}

/**
 * @brief 根据用户名获取用户ID
 * @param name 用户名
 * @return int 成功返回用户ID，失败返回0
 * @details 从数据库中查询指定用户名对应的用户ID
 */
int Account_Perst_GetUserUidFromName(char *name)
{
    MYSQL_RES *res;  // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的一行数据
    int rtn = 0;  // 返回值，默认为0
    char SQL[100];  // SQL语句缓冲区
    
    // 构建SELECT SQL语句，查询指定用户名的UID
    sprintf(SQL, "SELECT uid FROM account WHERE `name` = '%s'", name);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 获取结果集中的第一行
    row = mysql_fetch_row(res);
    if (row)  // 如果存在结果
        rtn = atoi(row[0]);  // 将字符串转换为整数UID
    
    mysql_free_result(res);  // 释放结果集内存
    return rtn;  // 返回用户ID或0
}