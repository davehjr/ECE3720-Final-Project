// Compile in terminal with:
// cd ~/source/repos/uart_tx
// g++ uart_tx.cpp -o uart_tx
// ./uart_tx

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <stdint.h>

int main()
{
    
    int fd = open("/dev/ttyAMA0", O_RDWR | O_NOCTTY);
    if (fd < 0) {
    perror("open");
    return -1;
    }
    printf("fd = %d\n", fd);
    
    struct termios tty;

    cfmakeraw(&tty);
    cfsetospeed(&tty, B9600);
    cfsetispeed(&tty, B9600);

    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    
    while (true) {
    uint8_t data = 0x03;
    write(fd, &data, 1);
    sleep(1); // 1 second
    }
    
    close(fd);

    return 0;
}
