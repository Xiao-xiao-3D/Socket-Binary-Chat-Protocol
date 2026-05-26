
/**
 * @file Friends_Persist.c
 * @brief 好友关系持久化操作实现文件
 * @details 实现了好友关系的数据库操作，包括添加好友、删除好友、处理好友请求等功能
 */

#include <stdio.h>      // 标准输入输出库
#include "Friends_Persist.h"   // 包含好友持久化头文件
#include "../Service/Friends_Srv.h"  // 包含好友服务头文件
#include "../Common/List.h"    // 包含链表操作头文件

extern MYSQL *mysql;  // 外部声明MySQL连接指针

/**
 * @brief 添加好友信息到数据库
 * @param uid 用户ID
 * @param fuid 好友用户ID
 * @return int 成功返回1，失败返回0
 * @details 将好友关系插入到数据库中，初始状态为0（待确认）
 */
int Friends_Perst_Add(int uid, int fuid)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建INSERT SQL语句，插入好友关系记录
    sprintf(SQL, "INSERT INTO friends VALUES('%d' ,'%d' ,'0')", uid, fuid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  
        return 0; 
    }
    
    return 1;  
}

/**
 * @brief 处理好友请求
 * @param uid 请求发起者用户ID
 * @param fuid 请求接收者用户ID
 * @param is_agree 是否同意请求，1表示同意，0表示拒绝
 * @return int 成功返回1，失败返回0
 * @details 根据是否同意好友请求，执行不同的数据库操作
 */
int Friends_Perst_Apply(int uid, int fuid, int is_agree)
{
    char SQL[150];  // SQL语句缓冲区
    
    if (is_agree)  // 同意好友请求
    {
        // 1. 更新原请求记录的状态为1（已同意）
        sprintf(SQL, "UPDATE friends SET state = '1' WHERE (uid ='%d' AND fuid = '%d')", uid, fuid);
        if (mysql_real_query(mysql, SQL, strlen(SQL)))
        {
            printf("%s", mysql_error(mysql));  // 打印错误信息
            return 0;  // 失败返回0
        }
        
        // 2. 为被请求方添加一条反向的好友记录
        sprintf(SQL, "INSERT INTO friends VALUES('%d', '%d', '1')", fuid, uid);
        if (mysql_real_query(mysql, SQL, strlen(SQL)))
        {
            // 如果记录已存在（可能是之前已经添加过），则忽略主键冲突错误
            if (mysql_errno(mysql) != 1062) // 1062是MySQL主键冲突错误码
            {
                printf("%s", mysql_error(mysql));  // 打印其他类型错误
                return 0;  // 失败返回0
            }
            // 主键冲突错误，说明记录已存在，忽略此错误
        }
    }
    else  // 拒绝好友请求
    {
        // 删除原请求记录
        sprintf(SQL, "DELETE FROM friends WHERE uid = '%d' AND fuid = '%d'", uid, fuid);
        if (mysql_real_query(mysql, SQL, strlen(SQL)))
        {
            printf("%s", mysql_error(mysql));  // 打印错误信息
            return 0;  // 失败返回0
        }
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 获取用户的好友列表
 * @param FriendsList 好友列表结构体指针（链表头）
 * @param uid 用户ID
 * @return int 成功返回1，失败返回0
 * @details 从数据库中查询用户的所有好友信息，并填充到好友列表链表中
 */
int Friends_Perst_GetList(friends_t *FriendsList, int uid)
{
    MYSQL_RES *res, *_res;  // 查询结果集指针
    MYSQL_ROW row, _row;    // 结果集中的行数据
    char SQL[100];          // SQL语句缓冲区
    friends_t *NewNode = NULL;  // 新好友节点指针
    
    // 构建SELECT SQL语句，查询已建立的好友关系（state=1）
    sprintf(SQL,
            "SELECT * FROM friends WHERE (uid = '%d' OR fuid = '%d') AND state = '1'",
            uid, uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 遍历结果集，处理每条好友记录
    while ((row = mysql_fetch_row(res)))
    {
        // 分配新的好友节点内存
        NewNode = (friends_t *)malloc(sizeof(friends_t));
        
        // 确定好友的UID：如果当前行的uid是自己，则好友UID是fuid，否则好友UID是uid
        if (uid == atoi(row[0])) {
            NewNode->uid = atoi(row[1]); // 好友UID是fuid
        } else {
            NewNode->uid = atoi(row[0]); // 好友UID是uid
        }
        
        NewNode->is_follow = atoi(row[2]);  // 是否关注
        NewNode->state = atoi(row[3]);       // 好友关系状态
        
        // 查询好友的详细信息
        sprintf(SQL, "SELECT * FROM account WHERE uid = '%d'", NewNode->uid);
        mysql_real_query(mysql, SQL, strlen(SQL));
        _res = mysql_store_result(mysql);
        _row = mysql_fetch_row(_res);
        
        if (_row == NULL)
        {
            // 好友UID不存在，跳过该记录
            mysql_free_result(_res);
            free(NewNode);
            continue;
        }
        
        // 填充好友详细信息
        strcpy(NewNode->name, _row[1]);     // 用户名
        NewNode->sex = atoi(_row[2]);       // 性别
        NewNode->is_online = atoi(_row[3]);  // 在线状态
        
        // 将新好友节点添加到链表头部
        List_AddHead(FriendsList, NewNode);
        
        mysql_free_result(_res);  // 释放子查询结果集
    }
    
    mysql_free_result(res);  // 释放主查询结果集
    return 1;  // 成功返回1
}

/**
 * @brief 填充好友结构体中的详细信息
 * @param Node 好友结构体指针
 * @return int 成功返回1，失败返回0
 * @details 根据好友UID查询账户信息，并填充到好友结构体中
 */
int Friends_Perst_GetFriendInfo(friends_t *Node)
{
    char SQL[100];  // SQL语句缓冲区
    MYSQL_RES *res; // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的行数据
    
    // 构建SELECT SQL语句，查询好友的账户信息
    sprintf(SQL, "SELECT * FROM account WHERE uid = '%d'", Node->uid);
    
    // 执行SQL语句
    mysql_real_query(mysql, SQL, strlen(SQL));
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 获取结果集中的第一行
    row = mysql_fetch_row(res);
    
    // 填充好友详细信息
    strcpy(Node->name, row[1]);     // 用户名
    Node->sex = atoi(row[2]);       // 性别
    Node->is_online = atoi(row[3]);  // 在线状态
    Node->is_follow = 0;            // 是否关注（默认0）
    Node->state = 0;                 // 好友关系状态（默认0）
    
    mysql_free_result(res);  // 释放结果集内存
    return 1;  // 成功返回1
}

/**
 * @brief 删除好友关系
 * @param uid 用户ID
 * @param fuid 好友用户ID
 * @return int 成功返回1，失败返回0
 * @details 删除数据库中用户与好友之间的双向好友关系记录
 */
int Friends_Perst_Del(int uid, int fuid)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建DELETE SQL语句，删除双向好友关系记录
    sprintf(SQL, "DELETE FROM friends WHERE (uid = '%d' AND fuid = '%d') OR (uid = '%d' AND fuid = '%d')", uid, fuid, fuid, uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}
