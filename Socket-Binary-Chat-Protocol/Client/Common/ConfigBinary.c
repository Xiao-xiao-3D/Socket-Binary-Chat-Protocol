#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ConfigBinary.h"

// 从二进制配置文件加载客户端配置
int load_client_config(const char *binary_path, client_config_t *config) {
    if (!config) return 0;
    
    FILE *binary_file = fopen(binary_path, "rb");
    if (!binary_file) {
        // 文件不存在是预期情况，不打印错误信息
        return 0;
    }
    
    size_t read_len = fread(config, sizeof(client_config_t), 1, binary_file);
    fclose(binary_file);
    
    if (read_len != 1) {
        return 0;
    }
    
    // 验证配置版本
    if (config->version != 1) {
        printf("配置版本不匹配\n");
        return 0;
    }
    
    return 1;
}
