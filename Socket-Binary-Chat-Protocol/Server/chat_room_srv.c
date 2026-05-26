
/**
 * @file chat_room_srv.c
 * @brief 聊天室服务器主入口文件
 * @details 负责服务器的初始化、配置加载、数据库连接以及启动连接服务
 */

#include <stdio.h>      
#include <unistd.h>    
#include <fcntl.h>      
#include <string.h>     
#include <stdlib.h>    
#include "Service/Connect.h"    
#include "Persistence/MySQL.h"  
#include "ConfigBinary.h"       

/**
 * @brief 服务器主函数
 * @details 程序入口点，负责初始化服务器配置、加载配置文件、连接数据库并启动服务器
 * @return 0 表示程序正常结束，非0表示异常结束
 */
int main()
{
    server_config_t config;       
    memset(&config, 0, sizeof(config));  
    
    config.version = CONFIG_VERSION;    // 配置版本号
    config.server_port = 5555;          
    config.db_port = 3306;             
    strcpy(config.host, "0.0.0.0");     
    strcpy(config.user, "root");        
    strcpy(config.pass, "123456");     
    strcpy(config.database, "chat_room"); 
    
    printf("使用默认配置: 端口=%d, 数据库=%s:%d\n", config.server_port, config.host, config.db_port);
    
    // 连接数据库
    if (MySQL_Connect(config.host, config.user, config.pass, config.database, config.db_port) == 0)
    {
        printf("数据库连接失败\n");
        exit(0); 
    }
    
    // 启动服务器连接服务，开始监听客户端连接
    Connect(config.server_port);
    
    return 0;  
}
