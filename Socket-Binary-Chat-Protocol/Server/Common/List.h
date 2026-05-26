
/**
 * @file List.h
 * @brief 单向链表操作宏定义头文件
 * @details 提供了一组用于操作单向链表的宏定义，包括初始化、插入、删除、遍历等功能
 */

#ifndef LIST_H_
#define LIST_H_

#include <stdlib.h>   // 标准库，提供malloc、free等函数
#include <assert.h>   // 断言库，用于调试时的参数检查

/**
 * @brief 初始化链表
 * @param list 链表头指针变量名
 * @param list_node_t 链表节点类型
 * @details 为链表头节点分配内存，并将其next指针设置为NULL
 * @note 链表必须为单向链表，链表节点必须包含next指针域
 */
#define List_Init(list, list_node_t)                       \
	{                                                      \
		list = (list_node_t *)malloc(sizeof(list_node_t)); \
		(list)->next = NULL;                               \
	}

/**
 * @brief 释放链表中所有节点（保留头节点）
 * @param list 链表头指针
 * @param list_node_t 链表节点类型
 * @details 遍历链表，释放所有节点内存，但保留头节点
 */
#define List_Free(list, list_node_t)            \
	{                                           \
		assert(NULL != list);                   \
		list_node_t *tmpPtr;                    \
		while (NULL != (tmpPtr = (list)->next)) \
		{                                       \
			(list)->next = tmpPtr->next;        \
			free(tmpPtr);                       \
		}                                       \
	}

/**
 * @brief 销毁整个链表
 * @param list 链表头指针
 * @param list_node_t 链表节点类型
 * @details 释放链表中所有节点内存，包括头节点，并将头指针置为NULL
 */
#define List_Destroy(list, list_node_t) \
	{                                   \
		assert(NULL != list);           \
		List_Free(list, list_node_t)    \
			free(list);                 \
		(list) = NULL;                  \
	}

/**
 * @brief 遍历链表
 * @param list 链表头指针
 * @param curPos 当前遍历到的节点指针变量名
 * @details 使用for循环遍历链表，从第一个有效节点开始，直到链表末尾
 * @example 使用方式：List_ForEach(list, cur) { // 处理cur节点 }
 */
#define List_ForEach(list, curPos) \
	for (curPos = (list)->next;    \
		 curPos != NULL;           \
		 curPos = curPos->next)

/**
 * @brief 链表头插法
 * @param list 链表头指针
 * @param newNode 新节点指针
 * @details 将新节点插入到链表头部
 */
#define List_AddHead(list, newNode)     \
	{                                   \
		(newNode)->next = (list)->next; \
		(list)->next = newNode;         \
	}

/**
 * @brief 链表尾插法
 * @param list 链表头指针
 * @param curPos 循环变量名
 * @param newNode 新节点指针
 * @details 将新节点插入到链表尾部
 */
#define List_AddTail(list, curPos, newNode)           \
	{                                                 \
		for (curPos = (list);; curPos = curPos->next) \
		{                                             \
			if ((curPos)->next == NULL)               \
			{                                         \
				(curPos)->next = (newNode);           \
				break;                                \
			}                                         \
		}                                             \
	}


// 将新节点newNode加入到node之前
#define List_InsertBefore(node, newNode) \
	{                                    \
		(newNode)->prev = (node)->prev;  \
		(node)->prev->next = newNode;    \
		(node)->prev = newNode;          \
		(newNode)->next = node;          \
	}

/**
 * @brief 在指定节点后插入新节点
 * @param node 目标节点指针
 * @param newNode 新节点指针
 * @details 将新节点插入到指定节点之后
 */
#define List_InsertAfter(node, newNode) \
	{                                   \
		(newNode)->next = node->next;   \
		(node)->next = newNode;         \
	}

/**
 * @brief 判断链表是否为空
 * @param list 链表头指针
 * @return int 链表为空返回真，否则返回假
 * @details 检查链表头指针是否存在且其next指针是否为NULL
 */
#define List_IsEmpty(list)  (((list) != NULL) && ((list)->next == NULL))

/**
 * @brief 删除并释放指定链表节点
 * @param head 链表头指针
 * @param node 要删除的节点指针
 * @param list_node_t 链表节点类型
 * @details 如果节点不是最后一个节点，则将下一个节点的数据复制到当前节点并删除下一个节点；
 *          如果是最后一个节点，则遍历链表找到前一个节点，将其next指针置为NULL，然后释放当前节点
 */
#define List_FreeNode(head, node, list_node_t)       \
	{                                                \
		assert(NULL != node);                        \
		if (node->next != NULL)                      \
		{                                            \
			list_node_t *temp = node->next;          \
			memcpy(node, temp, sizeof(list_node_t)); \
			free(temp);                              \
		}                                            \
		else                                         \
		{                                            \
			list_node_t *temp = head;                \
			while (temp->next != node)               \
				temp = temp->next;                   \
			temp->next = NULL;                       \
			free(node);                              \
			node = NULL;                             \
		}                                            \
	}

#endif /* LIST_H_ */
