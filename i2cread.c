// i2cread: minimal i2c register reader for aarch64 (static build)
// usage: i2cread <bus> <addr> <reg>          -> prints one byte
//        i2cread <bus> <addr> dump <n>       -> dumps n regs from 0x00
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

int main(int argc, char **argv) {
    if (argc < 4) { fprintf(stderr, "usage: %s bus addr reg [dump n]\n", argv[0]); return 1; }
    int fd = open(argv[1], O_RDWR);
    if (fd < 0) { perror("open"); return 1; }
    int addr = (int)strtol(argv[2], 0, 0);
    if (ioctl(fd, I2C_SLAVE_FORCE, addr) < 0) { perror("ioctl"); return 1; }
    unsigned char reg = (unsigned char)strtol(argv[3], 0, 0);
    if (write(fd, &reg, 1) != 1) { perror("write reg"); return 1; }
    if (argc >= 5 && !strcmp(argv[4], "dump")) {
        int n = atoi(argv[5]);
        for (int i = 0; i < n; i++) {
            unsigned char r = reg + i, v = 0;
            if (write(fd, &r, 1) != 1) { perror("seek"); return 1; }
            if (read(fd, &v, 1) != 1) { printf("%02x: --\n", r); continue; }
            printf("%02x: %02x\n", r, v);
        }
    } else {
        unsigned char v = 0;
        if (read(fd, &v, 1) != 1) { perror("read"); return 1; }
        printf("0x%02x\n", v);
    }
    close(fd);
    return 0;
}
