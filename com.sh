#!/bin/sh

# ==========================================
# 简单串口工具
#
# 使用:
#   ./com.sh ls
#       列出系统串口设备
#
#   ./com.sh <device> <baud>
#       配置串口并进入收发模式
#
# 示例:
#   ./com.sh ls
#   ./com.sh /dev/ttyUSB0 115200
#
# 依赖:
#   stty
# ==========================================


# 打印帮助信息
usage()
{
    echo "Usage:"
    echo "  $0 ls"
    echo "      list serial devices"
    echo ""
    echo "  $0 <device> <baud>"
    echo "      open serial terminal"
    echo ""
    echo "Example:"
    echo "  $0 ls"
    echo "  $0 /dev/ttyUSB0 115200"
}


# ------------------------------------------
# 列出串口设备
#
# 常见 Linux 串口:
#   ttyUSB  USB转串口
#   ttyACM  USB CDC设备(STM32虚拟串口等)
#   ttyS    PC传统串口
#   ttyAMA  ARM串口
#   ttyTHS  NVIDIA串口
# ------------------------------------------
list_tty()
{
    echo "Available serial devices:"

    found=0

    for dev in /dev/ttyUSB* \
               /dev/ttyACM* \
               /dev/ttyS* \
               /dev/ttyAMA* \
               /dev/ttyTHS*
    do
        # 通配符没有匹配时跳过
        [ -e "$dev" ] || continue

        found=1

        # 检查是否有读权限
        if [ -r "$dev" ]; then
            echo "  $dev"
        else
            echo "  $dev (permission denied)"
        fi
    done


    # 没找到设备
    if [ $found -eq 0 ]; then
        echo "  none"
    fi
}


# ------------------------------------------
# 打开串口
#
# 参数:
#   $1  串口设备
#   $2  波特率
#
# 串口格式:
#   8N1:
#       8 数据位
#       N 无校验
#       1 停止位
#
# raw:
#   原始模式，不处理控制字符
#
# -echo:
#   禁止本地回显
# ------------------------------------------
open_com()
{
    DEV=$1
    BAUD=$2


    # 检查设备是否存在
    if [ ! -e "$DEV" ]; then
        echo "Error: $DEV not found"
        exit 1
    fi


    echo "Configure $DEV $BAUD bps"


    # 配置串口参数
    stty -F "$DEV" \
        "$BAUD" \
        cs8 \
        -parenb \
        -cstopb \
        raw \
        -echo


    # stty失败退出
    if [ $? -ne 0 ]; then
        echo "stty configure failed"
        exit 1
    fi


    echo "--------------------------------"
    echo "Serial opened"
    echo "Device : $DEV"
    echo "Baud   : $BAUD"
    echo "Ctrl+C exit"
    echo "--------------------------------"


    # --------------------------------------
    # 后台接收串口数据
    #
    # cat持续读取串口:
    #   STM32 -> PC
    # --------------------------------------
    cat "$DEV" &
    RX_PID=$!


    # 捕获退出信号
    # Ctrl+C 时关闭后台cat
    trap "
        kill $RX_PID 2>/dev/null
        exit
    " INT TERM


    # --------------------------------------
    # 前台发送数据
    #
    # stdin:
    #       键盘输入
    #
    # dd:
    #       单字节发送
    #
    # 使用bs=1避免等待换行
    # --------------------------------------
    while true
    do
        dd if=/dev/stdin \
           of="$DEV" \
           bs=1 \
           count=1 \
           2>/dev/null
    done
}



# ==========================================
# 主程序入口
# ==========================================

case "$1" in

    # 列出串口
    ls)
        list_tty
        ;;


    # 没有参数
    "")
        usage
        exit 1
        ;;


    # 打开串口
    *)
        if [ $# -ne 2 ]; then
            usage
            exit 1
        fi

        open_com "$1" "$2"
        ;;

esac