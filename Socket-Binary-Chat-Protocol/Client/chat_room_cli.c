
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <stdlib.h>
#include "./View/Main_UI.h"
#include "./Service/Connect.h"
#include "./Common/ConfigBinary.h"
extern int sock_fd;
int gl_uid; // 记录登录用户的uid
int main(int agc, char **argv)
{
    // 获取客户端配置
    char host[50];
    int port;
    
    if (agc > 2)
    {
        // 使用命令行参数
        strcpy(host, argv[1]);
        port = (unsigned short)atoi(argv[2]);
    }
    else
    {
        // 使用配置文件
        client_config_t config;
        if (load_client_config("config.bin", &config))
        {
            printf("成功加载二进制配置文件\n");
            strcpy(host, config.host);
            port = config.port;
        }
        else
        {
            printf("配置文件加载失败，使用默认配置!\n");
            // 使用默认配置
            strcpy(host, "127.0.0.1");
            port = 5555;
        }
    }
    
    Connect(host, port);
    Main_UI_Hello(gl_uid);
    close(sock_fd);
}
