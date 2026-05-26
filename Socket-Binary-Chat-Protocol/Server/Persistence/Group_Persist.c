
/**
 * @file Group_Persist.c
 * @brief 群组持久化操作实现文件
 * @details 实现了群组信息的数据库操作，包括群组创建、成员管理、权限检查等功能
 * @author 未知
 * @date 未知
 */

#include <stdio.h>      // 标准输入输出库
#include <string.h>     // 字符串处理函数
#include "./MySQL.h"       // 包含MySQL连接管理头文件
#include "./Group_Persist.h"   // 包含群组持久化头文件
#include "../Service/Group_Srv.h"  // 包含群组服务头文件
#include "../Common/List.h"    // 包含链表操作头文件

#include "../Service/Group_Srv.h"  // 重复包含，建议移除

extern MYSQL *mysql;  // 外部声明MySQL连接指针

/**
 * @brief 检查群名是否存在
 * @param name 群组名称
 * @return int 存在返回群组ID，不存在返回0
 * @details 查询数据库中是否存在指定名称的群组
 */
int Group_Perst_IsGroup(const char *name)
{
    char SQL[100];  // SQL语句缓冲区
    MYSQL_RES *res; // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的行数据
    int rtn = 0;    // 返回值，默认为0（不存在）
    
    // 构建SELECT SQL语句，查询指定名称的群组ID
    sprintf(SQL, "SELECT gid FROM `groups` WHERE `name` = '%s'", name);
    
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
        rtn = atoi(row[0]);  // 将字符串转换为整数群组ID
    
    mysql_free_result(res);  // 释放结果集内存
    return rtn;  // 返回群组ID或0
}

/**
 * @brief 创建新群组
 * @param uid 创建者用户ID
 * @param name 群组名称
 * @return int 成功返回群组ID，失败返回0
 * @details 在数据库中创建新群组，并将创建者添加为群主
 */
int Group_Perst_Create(int uid, const char *name)
{
    int gid;  // 群组ID
    char SQL[100];  // SQL语句缓冲区
    
    // 构建INSERT SQL语句，创建新群组
    sprintf(SQL, "INSERT INTO `groups` VALUES(NULL ,'%s', '%d' , 1)", name, uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 获取刚插入记录的自增ID（群组ID）
    sprintf(SQL, "SELECT LAST_INSERT_ID()");
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 存储查询结果
    MYSQL_RES *res = mysql_store_result(mysql);
    MYSQL_ROW row = mysql_fetch_row(res);
    gid = atoi(row[0]);  // 将字符串转换为整数群组ID
    
    // 将创建者添加为群主（权限为2）
    sprintf(SQL, "INSERT INTO group_member VALUES('%d' ,'%d','2')", gid, uid);
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return gid;  // 成功返回群组ID
}

/**
 * @brief 添加成员到群组
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 成功返回1，失败返回0
 * @details 将指定用户添加到指定群组，默认权限为0（普通成员）
 */
int Group_Perst_AddMember(int gid, int uid)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建INSERT SQL语句，添加群成员
    sprintf(SQL, "INSERT INTO group_member VALUES('%d' ,'%d','0')", gid, uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 从群组中删除成员
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 成功返回1，失败返回0
 * @details 从指定群组中删除指定用户，可用于踢人或退群操作
 */
int Group_Perst_DeleteMember(int gid, int uid)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建DELETE SQL语句，删除群成员
    sprintf(SQL, "DELETE FROM group_member WHERE (gid = '%d' AND uid ='%d')", gid, uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 删除群组及所有群成员
 * @param gid 群组ID
 * @return int 成功返回1，失败返回0
 * @details 删除指定群组，并同时删除该群组的所有成员记录
 */
int Group_Perst_Delete(int gid)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 1. 删除群组记录
    sprintf(SQL, "DELETE FROM `groups` WHERE gid = '%d'", gid);
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 2. 删除该群组的所有成员记录
    sprintf(SQL, "DELETE FROM group_member WHERE gid = '%d'", gid);
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}

/**
 * @brief 获取用户所在的所有群组
 * @param MyGroupList 群组列表结构体指针
 * @param uid 用户ID
 * @return int 成功返回1，失败返回0
 * @details 查询数据库中用户所在的所有群组，并填充到群组列表结构体中
 */
int Group_Perst_GetMyGroup(group_t *MyGroupList, int uid)
{
    group_t *NewNode;  // 新群组节点指针
    char SQL[100];      // SQL语句缓冲区
    MYSQL_RES *res;     // 查询结果集指针
    MYSQL_ROW row;      // 结果集中的行数据
    
    // 构建SELECT SQL语句，查询用户所在的所有群组ID
    sprintf(SQL, "SELECT gid FROM group_member WHERE uid = '%d'", uid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 遍历结果集，处理每个群组
    while ((row = mysql_fetch_row(res)))
    {
        // 获取群组详细信息
        NewNode = Group_Perst_GetInfo(atoi(row[0]));
        
        // 将新群组节点添加到链表头部
        List_AddHead(MyGroupList, NewNode);
    }
    
    mysql_free_result(res);  // 释放结果集内存
    return 1;  // 成功返回1
}

/**
 * @brief 获取群组的所有成员
 * @param GroupMember 群成员列表结构体指针
 * @param gid 群组ID
 * @return int 成功返回1，失败返回0
 * @details 查询数据库中指定群组的所有成员，并填充到群成员列表结构体中
 */
int Group_Perst_GetGroupMember(group_member_t *GroupMember, int gid)
{
    MYSQL_RES *res, *_res;  // 查询结果集指针
    MYSQL_ROW row, _row;    // 结果集中的行数据
    char SQL[100];          // SQL语句缓冲区
    group_member_t *NewNode;  // 新群成员节点指针
    
    // 构建SELECT SQL语句，查询群组的所有成员
    sprintf(SQL, "SELECT * FROM group_member WHERE gid = '%d'", gid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 遍历结果集，处理每个群成员
    while ((row = mysql_fetch_row(res)))
    {
        // 构建SELECT SQL语句，查询成员的账户信息
        sprintf(SQL, "SELECT * FROM account WHERE uid = '%s'", row[1]);
        if (mysql_real_query(mysql, SQL, strlen(SQL)))
        {
            printf("%s", mysql_error(mysql));  // 打印错误信息
            return 0;  // 失败返回0
        }
        
        // 存储子查询结果
        _res = mysql_store_result(mysql);
        _row = mysql_fetch_row(_res);
        
        // 分配新的群成员节点内存
        NewNode = (group_member_t *)malloc(sizeof(group_member_t));
        
        // 填充群成员基本信息
        NewNode->gid = atoi(row[0]);                      // 群组ID
        NewNode->user_info.uid = atoi(row[1]);             // 用户ID
        strcpy(NewNode->user_info.name, _row[1]);          // 用户名
        NewNode->user_info.sex = atoi(_row[2]);            // 性别
        NewNode->user_info.is_online = atoi(_row[3]);       // 在线状态
        NewNode->user_info.is_follow = 0;                 // 是否关注（默认0）
        NewNode->user_info.state = 0;                    // 好友关系状态（默认0）
        NewNode->user_info.next = NULL;                  // 链表指针（默认NULL）
        NewNode->permission = atoi(row[2]);               // 成员权限
        
        // 将新群成员节点添加到链表头部
        List_AddHead(GroupMember, NewNode);
        
        mysql_free_result(_res);  // 释放子查询结果集
    }
    
    mysql_free_result(res);  // 释放主查询结果集
    return 1;  // 成功返回1
}

/**
 * @brief 查找用户是否为群成员
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 是群成员返回1，不是返回0
 * @details 检查数据库中指定用户是否为指定群组的成员
 */
int Group_Perst_FindGroupMember(int gid, int uid)
{
    char SQL[100];  // SQL语句缓冲区
    MYSQL_RES *res; // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的行数据
    
    // 构建SELECT SQL语句，查询用户是否为群成员
    sprintf(SQL, "SELECT * FROM `group_member` WHERE `uid` = '%d' And `gid` = '%d'", uid, gid);
    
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
    {
        mysql_free_result(res);  // 释放结果集内存
        return 1;  // 是群成员
    }
    
    mysql_free_result(res);  // 释放结果集内存
    return 0;  // 不是群成员
}

/**
 * @brief 检查成员是否拥有群权限
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 有权限返回1，否则返回0
 * @details 检查指定用户是否为群主或拥有群组管理权限（permission!=0）
 */
int Group_Perst_HavePermission(int gid, int uid)
{
    char SQL[100];  // SQL语句缓冲区
    MYSQL_RES *res; // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的行数据
    
    // 构建SELECT SQL语句，查询用户是否拥有群权限
    sprintf(SQL, "SELECT * FROM `group_member` WHERE `uid` = '%d' And `gid` = '%d' And `permission`!='0'", uid, gid);
    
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
    {
        mysql_free_result(res);  // 释放结果集内存
        return 1;  // 有权限
    }
    
    mysql_free_result(res);  // 释放结果集内存
    return 0;  // 无权限
}

/**
 * @brief 获取群组详细信息
 * @param gid 群组ID
 * @return group_t* 成功返回群组信息结构体指针，失败返回NULL
 * @details 查询数据库中指定群组的详细信息，并返回动态分配的群组信息结构体
 */
group_t *Group_Perst_GetInfo(int gid)
{
    MYSQL_RES *res; // 查询结果集指针
    MYSQL_ROW row;  // 结果集中的行数据
    char SQL[100];  // SQL语句缓冲区
    
    // 分配新的群组信息结构体内存
    group_t *NewNode = (group_t *)malloc(sizeof(group_t));
    NewNode->gid = gid;  // 设置群组ID
    
    // 构建SELECT SQL语句，查询群组详细信息
    sprintf(SQL, "SELECT * FROM `groups` WHERE gid = '%d'", NewNode->gid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s", mysql_error(mysql));  // 打印错误信息
        return NULL;  // 失败返回NULL
    }
    
    // 存储查询结果
    res = mysql_store_result(mysql);
    
    // 获取结果集中的第一行
    row = mysql_fetch_row(res);
    
    // 填充群组详细信息
    strcpy(NewNode->name, row[1]);  // 群组名称
    NewNode->owner = atoi(row[2]);   // 群主用户ID
    NewNode->num = atoi(row[3]);     // 群成员数量
    
    mysql_free_result(res);  // 释放结果集内存
    return NewNode;  // 返回群组信息结构体指针
}

/**
 * @brief 修改群组名称
 * @param gid 群组ID
 * @param new_name 新群组名称
 * @return int 成功返回1，失败返回0
 * @details 更新数据库中指定群组的名称
 */
int Group_Perst_UpdateName(int gid, const char *new_name)
{
    char SQL[100];  // SQL语句缓冲区
    
    // 构建UPDATE SQL语句，修改群组名称
    sprintf(SQL, "UPDATE `groups` SET name = '%s' WHERE gid = '%d'", new_name, gid);
    
    // 执行SQL语句
    if (mysql_real_query(mysql, SQL, strlen(SQL)))
    {
        printf("%s\n", mysql_error(mysql));  // 打印错误信息
        return 0;  // 失败返回0
    }
    
    return 1;  // 成功返回1
}
