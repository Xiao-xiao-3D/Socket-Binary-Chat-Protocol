
#include <stdio.h>
#include <string.h>
#include "./Group_UI.h"
#include "../Common/Common.h"
#include "../Common/List.h"
#include "../Service/Group_Srv.h"
#include "../Service/Friends_Srv.h"

extern group_t *GroupList;
extern friends_t *FriendsList;
void Group_UI_Create()
{
    char gname[30];
    printf("\e[33m请输入要创建的群名称:\e[0m");
    sgets(gname, 30);
    Group_Srv_Create(gname);
}

void Group_UI_ShowList()
{
    static int g_num = 0;
    printf("\e[33m▶ 群聊列表(%d)\e[0m\n", g_num);
    g_num = 0;
    group_t *g;
    List_ForEach(GroupList, g)
    {
        printf("   \e[37m%s\e[0m", g->name);
        if (g->NewMsgNum > 0)
            printf(" (\e[31m%d\e[0m)", g->NewMsgNum);
        printf("\n");
        g_num++;
    }
}

void Group_UI_AddMember(int gid)
{
    char name[30];
    printf("\e[33m请输入要邀请的好友名称:\e[0m");
    scanf("%30s", name);
    ffflush();
    friends_t *f;
    List_ForEach(FriendsList, f)
    {
        if (strcmp(f->name, name) == 0)
            break;
    }
    if (f == NULL)
    {
        printf("\e[37m%s 不是你的好友，无法邀请\e[0m", name);
        getchar();
        return;
    }
    Group_Srv_AddMember(gid, f->uid);
}

// void Group_UI_RemoveMember()
// {
//     char name[30];
//     printf("请输入要删除的成员名称:");
//     scanf("%30s", name);
//     ffflush();
//     Group_Srv_RemoveMember(curGroup, name);
// }
