#include "uart.h"

Uart::Uart(const char * device)
{
  fd = open(device, O_RDWR | O_NOCTTY);
  if (fd == -1) {
    printf("Can't open device.\n");
    usleep(1000000);
    return;
  }

  struct termios settings;
  tcgetattr(fd, &settings);
  cfsetospeed(&settings, B115200);
  cfsetispeed(&settings, B115200);
  // 配置字符位数、停止位、奇偶校验
  settings.c_cflag &= ~PARENB;
  settings.c_cflag &= ~CSTOPB;
  settings.c_cflag &= ~CSIZE;
  settings.c_cflag |= CS8;
  settings.c_cflag &= ~CRTSCTS;           // 禁用硬件流控
  settings.c_cflag |= (CLOCAL | CREAD);   // 忽略调制解调器状态，使能接收
  // 禁用所有输入字节转换（防止 CR->LF、XOFF 吞字节等问题）
  settings.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP |
                        INLCR  | IGNCR  | ICRNL  | IXON |
                        IXOFF  | IXANY);
  // 禁用输出字节转换（防止 LF 被扩展为 CR+LF，导致 13 字节变 16 字节）
  settings.c_oflag &= ~OPOST;
  // 禁用规范模式、回显和信号
  settings.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
  // 最少读 1 个字节，无超时
  settings.c_cc[VMIN]  = 1;
  settings.c_cc[VTIME] = 0;

  tcsetattr(fd, TCSANOW, &settings);

  return;
}

Uart::~Uart()
{
  close(fd);
}

int Uart::uart_write(const char * data, int length)
{
  return write(fd, data, length);
}

int Uart::uart_read(char * buffer, int length)
{
  return read(fd, buffer, length);
}
