/*********************************************************************************************************
 *  ------------------------------------------------------------------------------------------------------
 *  file description
 *  ------------------------------------------------------------------------------------------------------
 *         \file  queue.c
 *        \brief  This is a C language queue
 *       \author  Lamdonn
 *      \version  1.0.0
 ********************************************************************************************************/
/*********************************************************************************************************
  MIT License

  Copyright (C) 2023 Lamdonn.

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  THE SOFTWARE.
 ********************************************************************************************************/
#include "queue.h"

#define at(i)                       (((char *)(queue->base))+(i)*(queue->dsize)) /* address of void array */

static void* queue_memcpy(void* dest, const void* src, int n)
{
    char* dst = dest;				// 目标地址指针（按字节操作）
    const char* s = src;			// 源地址指针（只读）
    while (n--) *dst++ = *s++;		// 逐字节复制数据
    return dest;					// 返回目标地址
}

int queue_push_front(queue queue, void* data)
{
    if (!queue) return 0;			// 检查队列指针有效性
    if (queue->size == queue->capacity) return 0;	 // 检查队列是否已满
    queue->head = (queue->head + queue->capacity - 1) % queue->capacity;	// 移动头指针（向前循环移位）
    if (data) queue_memcpy(at(queue->head), data, queue->dsize);			// 复制数据到新头部
    queue->size++;					// 更新队列大小
    return 1;						// 插入成功
}	

int queue_push_back(queue queue, void* data)
{
    if (!queue) return 0;			// 检查队列指针有效性
    if (queue->size == queue->capacity) return 0;	// 检查队列是否已满
    if (data) queue_memcpy(at(queue->tail), data, queue->dsize);			// 复制数据到尾部
    queue->tail = (queue->tail + 1) % queue->capacity;						// 尾指针后移
    queue->size++;					// 更新队列大小
    return 1;						// 插入成功
}

int queue_pop_front(queue queue, void* data)
{
    if (!queue) return 0;			// 检查队列指针有效性
    if (queue->size == 0) return 0; // 检查队列是否为空
    if (data) queue_memcpy(data, at(queue->head), queue->dsize);			// 拷贝队首元素到用户缓冲区
    queue->head = (queue->head + 1) % queue->capacity;						// 头指针循环后移
    __disable_irq();				// 关中断（保证原子操作）
    queue->size--;					// 更新队列大小
    __enable_irq();					// 开中断
    return 1;						// 操作成功
}

int queue_pop_back(queue queue, void* data)
{
    if (!queue) return 0;			// 检查队列指针有效性
    if (queue->size == 0) return 0;	// 检查队列是否为空
    queue->tail = (queue->tail + queue->capacity - 1) % queue->capacity;	// 尾指针循环前移
    if (data) queue_memcpy(data, at(queue->tail), queue->dsize);			// 拷贝队尾元素到用户缓冲区
    queue->size--;					// 更新队列大小
    return 1;						// 操作成功
}

void queue_clear(queue queue)
{
    if (!queue) return;
    queue->tail = 0;
    queue->head = 0;
    queue->size = 0;
}

void* queue_data(queue queue, int index)
{
    if (!queue) return 0;
    if (index < 0 || index >= queue->size) return 0;
    return (void*)at((queue->head + index) % (queue->capacity));
}
