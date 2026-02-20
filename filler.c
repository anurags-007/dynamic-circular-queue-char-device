#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include "queue_ioctl.h"

#define DRIVER_NAME "/dev/anurag"

int main(void) {
    int fd = open(DRIVER_NAME, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        return 1;
    }

    struct data *d = malloc(sizeof(struct data));
    d->length = 3;
    d->data = malloc(3);
    memcpy(d->data, "xyz", 3);

    printf("Pushing data: xyz\n");
    int ret = ioctl(fd, PUSH_DATA, d);
    if (ret < 0) {
        perror("IOCTL PUSH_DATA failed");
    }

    close(fd);
    free(d->data);
    free(d);
    return ret;
}
