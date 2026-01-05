#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <vector>
#include <linux/videodev2.h>
#include "sys/mman.h"

int main()
{
    int ret = 0;
    //=====================1. 打开设备 ============================
    int fd = open("/dev/video0", O_RDWR);
    if (fd == -1)
    {
        perror("open video device");
        return -1;
    }
    //====================2. 获取设备能力 ============================
    struct v4l2_capability cap;
    ret = ioctl(fd, VIDIOC_QUERYCAP, &cap);
    if (ret == -1)
    {
        perror("get video cap");
        return -1;
    }

    // 2.1 检查是否支持视频捕获
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE))
    {
        fprintf(stderr, "Device doesn't supports video capture.\n");
        return -1;
    }
    else
    {
        printf("Device supports video capture.\n");
    }
    // 2.2 检查是否支持视频输出
    if (!(cap.capabilities & V4L2_CAP_VIDEO_OUTPUT))
    {
        fprintf(stderr, "\n");
        return -1;
    }
    else
    {
        printf("Device supports video output.\n");
    }

    //====================3. 设置视频格式 ============================

    struct v4l2_format fmt; // 带标签的联合体
    // type 是 标签(tag)：告诉内核“我这次要设置/查询的是哪种 buffer queue”
    // fmt 是 union：里面放了多种格式结构（pix, pix_mp, …），但同一时间只有一种是“被解释的那一种”
    memset(&fmt, 0, sizeof(fmt)); // 0. 必须清零

    // 3.1==========设置type============
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // USB 专用赛道
    // type 是“队列类型”，决定 union 的哪一支有效

    // 3.2 ======具体的参数 (根据你的 USB 摄像头实际能力)=======
    fmt.fmt.pix.width = 1280; // 想要的分辨率宽
    fmt.fmt.pix.height = 720; // 想要的分辨率高
    // 【重点】USB 摄像头为了保帧率，通常必须选 MJPEG (压缩格式)
    //  如果选 YUYV (无压缩)，带宽不够可能只能跑 5fps
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    // 扫描方式：现在的摄像头全是逐行扫描，填 NONE 即可
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    // 3.3 =========设置=========
    ret = ioctl(fd, VIDIOC_S_FMT, &fmt);
    if (ret == -1)
    {
        perror("set video format ");
        return -1;
    }
    //===============4. 向内核申请内存缓冲区============================
    //============这一步的命令是 VIDIOC_REQBUFS。
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req)); // 清0
    req.count = 4;                /// 1.==============最少 2 (双缓冲)，但 4 个更稳，能防止应用层处理太慢导致丢帧。
    // 2.================type: 必须和之前的 S_FMT 保持一致！(敲黑板)你之前填的是 V4L2_BUF_TYPE_VIDEO_CAPTURE，这里必须一模一样。申请的这些内存，是专门给视频采集队列用的
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    // 3.================memory: 内存映射方式 USB 摄像头最通用的是 MMAP (Memory Map)。意思是：内核在内核空间申请内存，然后映射到用户空间给你用。
    req.memory = V4L2_MEMORY_MMAP;
    ret = ioctl(fd, VIDIOC_REQBUFS, &req); // 将req交给内核
    if (ret == -1)
    {
        perror("request buffer");
        return -1;
    }
    //=======================5. 内存映射==================
    struct buffer
    {
        void *start;
        size_t length;
    };
    std::vector<buffer> bufs(req.count);

    for (int i = 0; i < req.count; i++)
    {
        struct v4l2_buffer buf;        // 此时buf.length 是不确定/没意义的
        memset(&buf, 0, sizeof(buf));  // 声明并清零 v4l2_buffer
        buf.type = req.type;           // 和设置的fmt格式一样VIDEO_CAPTURE
        buf.memory = V4L2_MEMORY_MMAP; // 告诉内核：我使用的是 mmap 方式申请的 buffer  和 REQBUFS 里的 req.memory 必须一致
        buf.index = i;                 // 告诉内核：我要查询第几个 buffer（0..count-1）
        ret = ioctl(fd, VIDIOC_QUERYBUF, &buf);
        /*你的程序陷入内核态。驱动程序根据你传入的 index，去内部表格里查到了第 i 号缓冲区的物理信息。结果： ioctl 返回成功后，buf 结构体被内核修改了！
    buf.length：变成真的长度（比如 1843200 字节）。
    buf.m.offset：变成真的物理偏移量（比如 0x100000*/
        if (ret == -1)
        {
            perror("VIDIOC_QUERYBUF");
            return -1;
        }
        bufs[i].length = buf.length; // 记录信息，因为buf在这里只是一个临时变量
        bufs[i].start = mmap(NULL, buf.length,
                             PROT_READ | PROT_WRITE,
                             MAP_SHARED,
                             fd, buf.m.offset);
        if (bufs[i].start == MAP_FAILED)
        {
                }
    }

    close(fd);
    return 0;
}
