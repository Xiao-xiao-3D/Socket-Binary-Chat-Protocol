/**
 * @file ConfigBinary.c
 * @brief 二进制配置文件处理实现文件
 * @details 实现了服务器和客户端配置的加载、保存和验证功能
 */

#include "ConfigBinary.h"   // 包含配置文件处理头文件
#include <string.h>        // 字符串处理函数
#include <stdlib.h>        // 标准库，提供内存分配等功能

/**
 * @brief 从二进制文件加载服务器配置
 * @param binary_path 二进制配置文件路径
 * @param config 服务器配置结构体指针，用于存储加载的配置
 * @return int 成功返回1，失败返回0
 * @details 从指定的二进制文件中读取服务器配置，如果文件不存在、读取失败或版本号不匹配则返回失败
 */
int load_server_config(const char *binary_path, server_config_t *config) {
    FILE *binary_file = fopen(binary_path, "rb");  // 以二进制只读模式打开文件
    if (!binary_file) {
        // 文件不存在是预期情况，不打印错误信息，直接返回失败
        return 0;
    }
    
    // 读取整个配置结构体
    size_t read_len = fread(config, 1, sizeof(*config), binary_file);
    fclose(binary_file);  // 关闭文件
    
    // 检查读取的字节数是否与配置结构体大小匹配
    if (read_len != sizeof(*config)) {
        perror("Failed to read server config");  // 打印系统错误信息
        return 0;
    }
    
    // 验证配置文件版本号是否匹配当前程序期望的版本号
    if (config->version != CONFIG_VERSION) {
        fprintf(stderr, "Config version mismatch! Expected %d, got %d\n", CONFIG_VERSION, config->version);
        return 0;
    }
    
    return 1;  // 配置加载成功
}

/**
 * @brief 从二进制文件加载客户端配置
 * @param binary_path 二进制配置文件路径
 * @param config 客户端配置结构体指针，用于存储加载的配置
 * @return int 成功返回1，失败返回0
 * @details 从指定的二进制文件中读取客户端配置，如果文件不存在、读取失败或版本号不匹配则返回失败
 */
int load_client_config(const char *binary_path, client_config_t *config) {
    FILE *binary_file = fopen(binary_path, "rb");  // 以二进制只读模式打开文件
    if (!binary_file) {
        // 文件不存在是预期情况，不打印错误信息，直接返回失败
        return 0;
    }
    
    // 读取整个配置结构体
    size_t read_len = fread(config, 1, sizeof(*config), binary_file);
    fclose(binary_file);  // 关闭文件
    
    // 检查读取的字节数是否与配置结构体大小匹配
    if (read_len != sizeof(*config)) {
        perror("Failed to read client config");  // 打印系统错误信息
        return 0;
    }
    
    // 验证配置文件版本号是否匹配当前程序期望的版本号
    if (config->version != CONFIG_VERSION) {
        fprintf(stderr, "Config version mismatch! Expected %d, got %d\n", CONFIG_VERSION, config->version);
        return 0;
    }
    
    return 1;  // 配置加载成功
}

/**
 * @brief 保存服务器配置到二进制文件
 * @param binary_path 二进制配置文件路径
 * @param config 服务器配置结构体指针，包含要保存的配置
 * @return int 成功返回1，失败返回0
 * @details 将服务器配置结构体写入到指定的二进制文件中，如果文件打开失败或写入失败则返回失败
 */
int save_server_config(const char *binary_path, const server_config_t *config) {
    FILE *binary_file = fopen(binary_path, "wb");  // 以二进制写入模式打开文件
    if (!binary_file) {
        perror("Failed to open binary file");  // 打印系统错误信息
        return 0;
    }
    
    // 写入整个配置结构体
    size_t written = fwrite(config, 1, sizeof(*config), binary_file);
    fclose(binary_file);  // 关闭文件
    
    // 检查写入的字节数是否与配置结构体大小匹配，匹配则返回成功，否则返回失败
    return (written == sizeof(*config)) ? 1 : 0;
}

/**
 * @brief 保存客户端配置到二进制文件
 * @param binary_path 二进制配置文件路径
 * @param config 客户端配置结构体指针，包含要保存的配置
 * @return int 成功返回1，失败返回0
 * @details 将客户端配置结构体写入到指定的二进制文件中，如果文件打开失败或写入失败则返回失败
 */
int save_client_config(const char *binary_path, const client_config_t *config) {
    FILE *binary_file = fopen(binary_path, "wb");  // 以二进制写入模式打开文件
    if (!binary_file) {
        perror("Failed to open binary file");  // 打印系统错误信息
        return 0;
    }
    
    // 写入整个配置结构体
    size_t written = fwrite(config, 1, sizeof(*config), binary_file);
    fclose(binary_file);  // 关闭文件
    
    // 检查写入的字节数是否与配置结构体大小匹配，匹配则返回成功，否则返回失败
    return (written == sizeof(*config)) ? 1 : 0;
}

/**
 * @brief 验证二进制配置文件的完整性
 * @param binary_path 二进制配置文件路径
 * @return int 配置文件有效返回1，无效返回0
 * @details 验证配置文件是否存在、可读，以及文件大小是否与配置结构体大小匹配
 */
int validate_config(const char *binary_path) {
    FILE *binary_file = fopen(binary_path, "rb");  // 以二进制只读模式打开文件
    if (!binary_file) {
        // 文件不存在是预期情况，不打印错误信息，直接返回失败
        return 0;
    }
    
    uint8_t version;  // 用于存储读取的版本号
    // 只读取版本号字段
    if (fread(&version, 1, sizeof(version), binary_file) != sizeof(version)) {
        fclose(binary_file);  // 关闭文件
        return 0;  // 读取失败，返回无效
    }
    
    // 将文件指针重置到文件开头
    fseek(binary_file, 0, SEEK_SET);
    
    // 检查版本号是否与当前程序期望的版本号匹配
    if (version == CONFIG_VERSION) {
        // 将文件指针移动到文件末尾，获取文件大小
        fseek(binary_file, 0, SEEK_END);
        size_t file_size = ftell(binary_file);  // 获取当前文件指针位置，即文件大小
        fclose(binary_file);  // 关闭文件
        
        // 检查文件大小是否与服务器配置或客户端配置结构体大小匹配
        if (file_size == sizeof(server_config_t) || file_size == sizeof(client_config_t)) {
            return 1;  // 文件大小匹配，返回有效
        }
    }
    
    fclose(binary_file);  // 关闭文件
    return 0;  // 版本号不匹配或文件大小不匹配，返回无效
}