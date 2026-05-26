/**
 * @file Group_Persist.h
 * @brief 群组持久化操作头文件
 * @details 提供了群组信息的数据库操作，包括群组创建、成员管理、权限检查等功能
 * @author 未知
 * @date 未知
 */

#ifndef _GROUP_PERSIST_H
#define _GROUP_PERSIST_H

#include "../Service/Group_Srv.h"   // 包含群组服务头文件

/**
 * @brief 检查群名是否存在
 * @param gname 群组名称
 * @return int 存在返回群组ID，不存在返回0
 * @details 查询数据库中是否存在指定名称的群组
 */
int Group_Perst_IsGroup(const char *gname);

/**
 * @brief 创建新群组
 * @param uid 创建者用户ID
 * @param name 群组名称
 * @return int 成功返回群组ID，失败返回0
 * @details 在数据库中创建新群组，并将创建者添加为群主
 */
int Group_Perst_Create(int uid, const char *name);

/**
 * @brief 添加成员到群组
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 成功返回1，失败返回0
 * @details 将指定用户添加到指定群组
 */
int Group_Perst_AddMember(int gid, int uid);

/**
 * @brief 从群组中删除成员
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 成功返回1，失败返回0
 * @details 从指定群组中删除指定用户，可用于踢人或退群操作
 */
int Group_Perst_DeleteMember(int gid, int uid);

/**
 * @brief 删除群组及所有群成员
 * @param gid 群组ID
 * @return int 成功返回1，失败返回0
 * @details 删除指定群组，并同时删除该群组的所有成员记录
 */
int Group_Perst_Delete(int gid);

/**
 * @brief 获取用户所在的所有群组
 * @param MyGroupList 群组列表结构体指针
 * @param uid 用户ID
 * @return int 成功返回群组数量，失败返回0
 * @details 查询数据库中用户所在的所有群组，并填充到群组列表结构体中
 */
int Group_Perst_GetMyGroup(group_t *MyGroupList, int uid);

/**
 * @brief 获取群组的所有成员
 * @param GroupMember 群成员列表结构体指针
 * @param gid 群组ID
 * @return int 成功返回成员数量，失败返回0
 * @details 查询数据库中指定群组的所有成员，并填充到群成员列表结构体中
 */
int Group_Perst_GetGroupMember(group_member_t *GroupMember, int gid);

/**
 * @brief 查找用户是否为群成员
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 是群成员返回1，不是返回0
 * @details 检查数据库中指定用户是否为指定群组的成员
 */
int Group_Perst_FindGroupMember(int gid, int uid);

/**
 * @brief 检查成员是否拥有群权限
 * @param gid 群组ID
 * @param uid 用户ID
 * @return int 有权限返回1，否则返回0
 * @details 检查指定用户是否为群主或拥有群组管理权限
 */
int Group_Perst_HavePermission(int gid, int uid);

/**
 * @brief 获取群组详细信息
 * @param gid 群组ID
 * @return group_t* 成功返回群组信息结构体指针，失败返回NULL
 * @details 查询数据库中指定群组的详细信息，并返回动态分配的群组信息结构体
 */
group_t *Group_Perst_GetInfo(int gid);

/**
 * @brief 修改群组名称
 * @param gid 群组ID
 * @param new_name 新群组名称
 * @return int 成功返回1，失败返回0
 * @details 更新数据库中指定群组的名称
 */
int Group_Perst_UpdateName(int gid, const char *new_name);

#endif /* _GROUP_PERSIST_H */
