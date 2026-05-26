#ifndef CONFIGBINARY_H
#define CONFIGBINARY_H

#include <stdint.h>
#include <stdbool.h>

// 客户端配置结构定义
#pragma pack(push, 1)
typedef struct {
    uint8_t version;        // 配置版本号
    char host[50];          // 服务器地址
    uint16_t port;          // 服务器端口
} client_config_t;
#pragma pack(pop)

/**
 * @brief 从二进制配置文件加载客户端配置
 * @param binary_path 二进制配置文件路径
 * @param config 配置结构指针
 * @return 成功返回1，失败返回0
 */
int load_client_config(const char *binary_path, client_config_t *config);

#endif // CONFIGBINARY_H
