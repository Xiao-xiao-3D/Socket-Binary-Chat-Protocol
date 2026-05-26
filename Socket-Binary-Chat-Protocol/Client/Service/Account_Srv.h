#ifndef _ACCOUNT_SRV_H
#define _ACCOUNT_SRV_H
#include "Connect.h"
#include "../Common/BinaryProtocol.h"

void Account_Srv_RecvIsOnline(char *msg_data);

/*
 * 注销登录
 */
int Account_Srv_Out();

int Account_Srv_SignIn(const char *name, int sex, const char *password);

int Account_Srv_Login(const char *name, const char *password);

#endif
