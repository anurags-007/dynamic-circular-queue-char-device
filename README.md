# Dynamic Circular Queue Linux Char Device

A Linux character device driver that implements a dynamic circular queue. The queue size is configurable via IOCTL, and the device supports blocking push/pop operations.

## Features
- **Dynamic Sizing**: Configure queue size at runtime.
- **Blocking IO**: Popping from an empty queue blocks the process until data is available. Pushing to a full queue blocks until space is available.
- **Process Safe**: Synchronized access using mutexes and wait queues.
- **IOCTL Interface**: Dedicated IOCTL calls for configuration, pushing, and popping.

## Usage

### 1. Build
```bash
make
```

### 2. Load Driver
```bash
sudo insmod queue_driver.ko
sudo chmod 666 /dev/anurag
```

### 3. Demo Tools
- **Configurator**: `./configurator` sets the initial queue size.
- **Reader**: `./reader` attempts to pop data (blocks if empty).
- **Filler**: `./filler` pushes data into the queue.

## IOCTL Commands
- `SET_SIZE_OF_QUEUE`: Takes `int*` to set buffer size.
- `PUSH_DATA`: Takes `struct data*` with length and buffer.
- `POP_DATA`: Takes `struct data*` with desired length; returns actual length popped.

## License
GPL
