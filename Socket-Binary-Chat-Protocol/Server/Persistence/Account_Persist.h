/**
 * @file Account_Persist.h
 * @brief 账户持久化操作头文件
 * @details 提供了账户信息的数据库操作，包括用户注册、登录验证、在线状态更新等功能
 * @author 未知
 * @date 未知
 */

#ifndef _ACCOUNT_PERSIST_H
#define _ACCOUNT_PERSIST_H

/**
 * @brief 修改用户的在线状态
 * @param uid 用户ID
 * @param is_online 在线状态，1表示在线，0表示离线
 * @return int 成功返回1，失败返回0
 * @details 更新数据库中用户的在线状态字段
 */
int Account_Perst_ChIsOnline(int uid, int is_online);

/**
 * @brief 检测用户名是否存在
 * @param name 用户名
 * @return int 如果存在返回用户ID，否则返回0
 * @details 查询数据库中是否存在指定用户名
 */
int Account_Perst_IsUserName(const char *name);

/**
 * @brief 添加新用户到数据库
 * @param name 用户名
 * @param sex 性别，1表示男，0表示女
 * @param password 用户密码
 * @return int 成功返回1，失败返回0
 * @details 将新用户信息插入到数据库中
 */
int Account_Perst_AddUser(const char *name, int sex, const char *password);

/**
 * @brief 验证用户ID和密码是否匹配
 * @param uid 用户ID
 * @param password 用户密码
 * @return int 匹配返回1，不匹配返回0
 * @details 检查数据库中指定用户ID的密码是否与输入密码一致
 */
int Account_Perst_MatchUserAndPassword(int uid, const char *password);

/**
 * @brief 根据用户ID获取用户名
 * @param uid 用户ID
 * @return char* 成功返回用户名字符串，失败返回NULL
 * @details 从数据库中查询指定用户ID对应的用户名
 * @note 返回的字符串需要手动释放内存
 */
char *Account_Perst_GetUserNameFromUid(int uid);

/**
 * @brief 根据用户名获取用户ID
 * @param name 用户名
 * @return int 成功返回用户ID，失败返回0
 * @details 从数据库中查询指定用户名对应的用户ID
 */
int Account_Perst_GetUserUidFromName(char *name);

#endif /* _ACCOUNT_PERSIST_H */
