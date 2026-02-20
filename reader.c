#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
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

    printf("Waiting for data (blocking)...\n");
    int ret = ioctl(fd, POP_DATA, d); // Fixed from PUSH_DATA in prompt
    if (ret < 0) {
        perror("IOCTL POP_DATA failed");
    } else {
        printf("Popped data: %.*s\n", d->length, d->data);
    }

    close(fd);
    free(d->data);
    free(d);
    return ret;
}
