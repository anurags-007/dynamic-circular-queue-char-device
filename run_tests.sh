#!/bin/bash

DEVICE="/dev/anurag"

echo "--- Testing Circular Queue Character Device ---"

# Step 1: Set a small size to test wrap-around
./configurator
# (Current configurator sets it to 100, which is fine)

# Step 2: Push multiple strings
./filler # Pushes "xyz" (3 bytes)
./filler # Pushes "xyz" (3 bytes)
./filler # Pushes "xyz" (3 bytes)

echo "Pushed 9 bytes total."

# Step 3: Run a modified reader that pops 9 bytes
gcc -o reader_9bytes reader.c -DREAD_SIZE=9
# I'll update reader.c to support custom size via macro or arg

# Actually, I'll just write a quick test C program for this
cat <<EOF > test_multi.c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include "queue_ioctl.h"

#define DRIVER_NAME "/dev/anurag"

int main(void) {
    int fd = open(DRIVER_NAME, O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    struct data d;
    d.length = 9;
    d.data = malloc(9);

    if (ioctl(fd, POP_DATA, &d) < 0) {
        perror("POP_DATA");
    } else {
        printf("Popped %d bytes: %.*s\n", d.length, d.length, d.data);
    }

    close(fd);
    free(d.data);
    return 0;
}
EOF

gcc test_multi.c -o test_multi
./test_multi

echo "--- Test Complete ---"
rm test_multi.c test_multi
