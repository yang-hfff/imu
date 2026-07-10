/**
 * @file    syscalls.c
 * @brief   新库（Newlib）系统调用桩，重定向至 USART1
 */

#include "stm32f10x.h"
#include <sys/stat.h>
#include <errno.h>

/**
 * @brief   _write — printf 等输出函数最终调用此函数，通过 USART1 发送
 * @param  file  文件描述符（未使用）
 * @param  ptr   数据指针
 * @param  len   数据长度
 * @return 实际发送的字节数
 */
int _write(int file, char *ptr, int len)
{
    (void)file;
    for (int i = 0; i < len; i++)
    {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
        USART_SendData(USART1, (uint8_t)ptr[i]);
    }
    return len;
}

/**
 * @brief   _close — 关闭文件（桩）
 * @return -1
 */
int _close(int file)
{
    (void)file;
    return -1;
}

/**
 * @brief   _fstat — 获取文件状态（桩，标记为字符设备）
 * @param  file 文件描述符（未使用）
 * @param  st   状态结构体
 * @return 0
 */
int _fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

/**
 * @brief   _isatty — 判断是否为终端
 * @param  file 文件描述符（未使用）
 * @return 1（视为终端）
 */
int _isatty(int file)
{
    (void)file;
    return 1;
}

/**
 * @brief   _lseek — 定位文件（桩，不可定位）
 * @return -1
 */
int _lseek(int file, int ptr, int dir)
{
    (void)file;
    (void)ptr;
    (void)dir;
    return -1;
}

/**
 * @brief   _read — 从文件读取（桩，不支持读取文件）
 * @return -1
 */
int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return -1;
}

void _exit(int status) { (void)status; while (1); }
int _kill(int pid, int sig) { (void)pid; (void)sig; return -1; }
int _getpid(void) { return 1; }

/**
 * @brief   _sbrk — 调整堆指针，用于 malloc 等动态内存分配
 * @param  incr 增量（可正可负）
 * @return 调整前的堆指针；失败返回 (void *)-1
 */
void *_sbrk(int incr)
{
    extern char _ebss;
    static char *heap_end;
    char *prev_heap_end;

    if (heap_end == 0)
        heap_end = &_ebss;

    prev_heap_end = heap_end;
    if (heap_end + incr > (char *)0x20010000)
    {
        errno = ENOMEM;
        return (void *)-1;
    }

    heap_end += incr;
    return (void *)prev_heap_end;
}
