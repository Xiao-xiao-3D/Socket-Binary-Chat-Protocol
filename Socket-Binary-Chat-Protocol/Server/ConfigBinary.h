/**
 * @file ConfigBinary.h
 * @brief 二进制配置文件处理头文件
 * @details 定义了服务器和客户端配置的结构体以及相关的二进制配置文件操作函数
 * @author 未知
 * @date 未知
 */

#ifndef _CONFIG_BINARY_H
#define _CONFIG_BINARY_H

#include <stdint.h>   // 定义固定宽度整数类型
#include <stdio.h>    // 标准输入输出库

/**
 * @def CONFIG_VERSION
 * @brief 配置文件版本号
 * @details 用于兼容性检查，当配置结构发生变化时，需要更新此版本号
 */
#define CONFIG_VERSION 1

/**
 * @struct server_config_t
 * @brief 服务器配置结构体
 * @details 存储服务器运行所需的所有配置信息，包括服务器端口、数据库连接信息等
 */
typedef struct {
    uint8_t version;         /**< 版本号，用于配置文件兼容性检查 */
    uint16_t server_port;    /**< 服务器监听端口 */
    uint16_t db_port;        /**< 数据库端口 */
    char host[50];           /**< 数据库主机地址，最多50个字符 */
    char user[30];           /**< 数据库用户名，最多30个字符 */
    char pass[50];           /**< 数据库密码，最多50个字符 */
    char database[50];       /**< 数据库名称，最多50个字符 */
} server_config_t;

/**
 * @struct client_config_t
 * @brief 客户端配置结构体
 * @details 存储客户端连接服务器所需的配置信息
 */
typedef struct {
    uint8_t version;         /**< 版本号，用于配置文件兼容性检查 */
    char host[50];           /**< 服务器地址，最多50个字符 */
    uint16_t port;           /**< 服务器端口 */
} client_config_t;

/**
 * @brief 从二进制文件加载服务器配置
 * @param binary_path 二进制配置文件路径
 * @param config 服务器配置结构体指针，用于存储加载的配置
 * @return int 成功返回1，失败返回0
 */
int load_server_config(const char *binary_path, server_config_t *config);

/**
 * @brief 从二进制文件加载客户端配置
 * @param binary_path 二进制配置文件路径
 * @param config 客户端配置结构体指针，用于存储加载的配置
 * @return int 成功返回1，失败返回0
 */
int load_client_config(const char *binary_path, client_config_t *config);

/**
 * @brief 保存服务器配置到二进制文件
 * @param binary_path 二进制配置文件路径
 * @param config 服务器配置结构体指针，包含要保存的配置
 * @return int 成功返回1，失败返回0
 */
int save_server_config(const char *binary_path, const server_config_t *config);

/**
 * @brief 保存客户端配置到二进制文件
 * @param binary_path 二进制配置文件路径
 * @param config 客户端配置结构体指针，包含要保存的配置
 * @return int 成功返回1，失败返回0
 */
int save_client_config(const char *binary_path, const client_config_t *config);

/**
 * @brief 验证二进制配置文件的完整性
 * @param binary_path 二进制配置文件路径
 * @return int 配置文件有效返回1，无效返回0
 */
int validate_config(const char *binary_path);

#endif /* _CONFIG_BINARY_H */