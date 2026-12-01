1、功能说明
    USB CDC 枚举和端点实验

2、使用环境
    硬件环境：工程对应的开发硬件平台 
    开发板：   N32L43XM-STB N32L40XM-STB V1.1

3、使用说明
    描述相关模块配置方法；例如:时钟，I/O等 
         1. SystemClock：48MHz
         2. USBClock: 48MHz

    描述Demo的测试步骤和现象 
         1. 编译后下载程序复位运行；
         2. 通过 USB 线连接 J3 USB 口，使用现有 CDC 描述符时，可在设备管理器中观察新增的虚拟 COM 口。
         3. 在 usb_desc.c 修改描述符，在 Virtual_Com_Port_Reset() 配置对应端点。业务收发可从 usb_endp.c 中的端点回调入手。

1. Function description
    USB CDC enumeration and endpoint exercises

2. Use environment
    Hardware environment: development hardware platform corresponding to the project 
    Development board:      N32L43XM-STB N32L40XM-STB V1.1

3. Instructions for use
    Describe the configuration method of related modules; for example: clock, I/O, etc. 
        1. SystemClock: 48MHz
        2. USBClock: 48MHz
                  
    Describe the test steps and phenomena of Demo 
        1. After compiling, download the program to reset and run;
        2. Connect a USB cable to J3. With the supplied CDC descriptors, Device Manager shows a virtual COM port after enumeration.
        3. Edit the descriptors in usb_desc.c and configure the corresponding endpoints in Virtual_Com_Port_Reset(). Use the callbacks in usb_endp.c to add application data handling.
