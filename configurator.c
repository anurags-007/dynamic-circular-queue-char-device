#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "queue_ioctl.h"

#define DRIVER_NAME "/dev/anurag"

int main(void) {
    int fd = open(DRIVER_NAME, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        return 1;
    }
    int size = 100;
    int ret = ioctl(fd, SET_SIZE_OF_QUEUE, &size);
    if (ret < 0) {
        perror("IOCTL SET_SIZE_OF_QUEUE failed");
    } else {
        printf("Queue size set to %d\n", size);
    }
    close(fd);
    return ret;
}
