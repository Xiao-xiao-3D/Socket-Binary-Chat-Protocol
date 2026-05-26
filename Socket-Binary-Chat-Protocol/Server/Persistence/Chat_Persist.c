
/**
 * @file Chat_Persist.c
 * @brief 聊天消息持久化操作实现文件
 * @details 实现了聊天消息的数据库操作，包括私聊消息、群聊消息的存储和查询功能
 */

#include <stdio.h>      // 标准输入输出库
#include <string.h>     // 字符串处理函数
#include <stdlib.h>     // 标准库，提供内存分配等功能
#include "./Chat_Persist.h"  // 包含聊天消息持久化头文件
#include <mysql/mysql.h>   // MySQL C API头文件

extern MYSQL *mysql;  // 外部声明MySQL连接指针

/**
 * @brief 存储私聊消息到数据库
 * @param from_uid 发送者用户ID
 * @param to_uid 接收者用户ID
 * @param msg 消息内容
 * @param is_offline 是否为离线消息，1表示离线，0表示在线
 * @return int 成功返回1，失败返回0
 * @details 将私聊消息插入到数据库中，记录发送者、接收者、消息内容和发送状态
 */
int Chat_Perst_Private(int from_uid, int to_uid, const char *msg, int is_offline)
{
    char SQL[100 + strlen(msg)];  // SQL语句缓冲区，大小根据消息长度动态调整
    
    // 构建INSERT SQL语句，插入私聊消息记录
    sprintf(SQL,
            "INSERT INTO private_rec VALUES('%d' ,'%d' ,'%s','%d')",
            from_uid, to_uid, msg, is_offline);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 存储群聊消息到数据库
 * @param uid 发送者用户ID
 * @param gid 群组ID
 * @param msg 消息内容
 * @param offlist 离线成员列表，格式为逗号分隔的用户ID字符串
 * @return int 成功返回1，失败返回0
 * @details 将群聊消息插入到数据库中，记录发送者、群组ID、消息内容和离线成员列表
 */
int Chat_Perst_Group(int uid, int gid, const char *msg, const char *offlist)
{
    char SQL[100 + strlen(msg)];  // SQL语句缓冲区，大小根据消息长度动态调整
    
    // 构建INSERT SQL语句，插入群聊消息记录
    sprintf(SQL,
            "INSERT INTO group_rec VALUES('%d' ,'%d' ,'%s','%s')",
            gid, uid, msg, offlist);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}

// 注释掉的函数声明，可能是未实现的功能
// int Chat_Perst_GetOffline(ugid)

/**
 * @brief 获取用户的离线私聊消息
 * @param uid 用户ID
 * @return MYSQL_RES* 成功返回查询结果集指针，失败返回NULL
 * @details 查询数据库中指定用户的所有离线私聊消息，并将这些消息标记为已读
 */
MYSQL_RES *Chat_Perst_GetOfflinePrivateMsg(int uid)
{
    char SQL[100];  // SQL语句缓冲区
    MYSQL_RES *res;  // 查询结果集指针
    
    // 构建SELECT SQL语句，查询指定用户的离线私聊消息
    sprintf(SQL, "SELECT msg FROM private_rec WHERE (to_uid = '%d' AND is_offline = 1)", uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return NULL;  // 失败返回NULL
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 构建UPDATE SQL语句，将查询到的离线消息标记为已读（is_offline=0）
    sprintf(SQL, "UPDATE private_rec set is_offline = '0' WHERE to_uid = '%d'", uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return NULL;  // 失败返回NULL
    }
    
    return res;  // 返回查询结果集指针
}

/**
 * @brief 获取两个用户之间的私聊记录
 * @param uid 第一个用户ID
 * @param fuid 第二个用户ID
 * @return MYSQL_RES* 成功返回查询结果集指针，失败返回NULL
 * @details 查询数据库中两个用户之间的所有历史私聊记录
 */
MYSQL_RES *Chat_Perst_GetPrivateRec(int uid, int fuid)
{
    char SQL[200];  // SQL语句缓冲区
    
    // 构建SELECT SQL语句，查询两个用户之间的所有私聊记录
    sprintf(SQL, "SELECT msg FROM private_rec WHERE ((to_uid = '%d' AND from_uid = '%d')" 
                 " OR (to_uid = '%d' AND from_uid = '%d'))",
            uid, fuid, fuid, uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return NULL;  // 失败返回NULL
    }
    
    // 存储查询结果并返回
    return mysql_store_result(mysql);
}
