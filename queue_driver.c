#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include "queue_ioctl.h"

#define DEVICE_NAME "anurag"
#define CLASS_NAME "qclass"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antigravity");
MODULE_DESCRIPTION("Dynamic Circular Queue Char Device");

static dev_t dev_num;
static struct cdev q_cdev;
static struct class *q_class = NULL;

struct queue_dev {
    char *buffer;
    int size;
    int head; // index to write
    int tail; // index to read
    int count;
    struct mutex lock;
    wait_queue_head_t read_queue;
    wait_queue_head_t write_queue;
};

static struct queue_dev q_dev;

static int q_open(struct inode *inode, struct file *file) {
    return 0;
}

static int q_release(struct inode *inode, struct file *file) {
    return 0;
}

static long q_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    int ret = 0;
    struct data user_data;
    char *temp_buf;
    int i;

    switch (cmd) {
        case SET_SIZE_OF_QUEUE:
            {
                int new_size;
                if (copy_from_user(&new_size, (int __user *)arg, sizeof(int)))
                    return -EFAULT;

                mutex_lock(&q_dev.lock);
                kfree(q_dev.buffer);
                q_dev.buffer = kmalloc(new_size, GFP_KERNEL);
                if (!q_dev.buffer) {
                    q_dev.size = 0;
                    mutex_unlock(&q_dev.lock);
                    return -ENOMEM;
                }
                q_dev.size = new_size;
                q_dev.head = 0;
                q_dev.tail = 0;
                q_dev.count = 0;
                mutex_unlock(&q_dev.lock);
                pr_info("Queue size set to %d\n", new_size);
                break;
            }

        case PUSH_DATA:
            {
                if (copy_from_user(&user_data, (struct data __user *)arg, sizeof(struct data)))
                    return -EFAULT;

                temp_buf = kmalloc(user_data.length, GFP_KERNEL);
                if (!temp_buf) return -ENOMEM;

                if (copy_from_user(temp_buf, user_data.data, user_data.length)) {
                    kfree(temp_buf);
                    return -EFAULT;
                }

                mutex_lock(&q_dev.lock);
                if (q_dev.size == 0) {
                    mutex_unlock(&q_dev.lock);
                    kfree(temp_buf);
                    return -EINVAL;
                }

                // Block if not enough space
                while (q_dev.count + user_data.length > q_dev.size) {
                    mutex_unlock(&q_dev.lock);
                    if (wait_event_interruptible(q_dev.write_queue, q_dev.count + user_data.length <= q_dev.size)) {
                        kfree(temp_buf);
                        return -ERESTARTSYS;
                    }
                    mutex_lock(&q_dev.lock);
                }

                // Copy to circular buffer
                for (i = 0; i < user_data.length; i++) {
                    q_dev.buffer[q_dev.head] = temp_buf[i];
                    q_dev.head = (q_dev.head + 1) % q_dev.size;
                    q_dev.count++;
                }

                mutex_unlock(&q_dev.lock);
                kfree(temp_buf);
                wake_up_interruptible(&q_dev.read_queue);
                break;
            }

        case POP_DATA:
            {
                if (copy_from_user(&user_data, (struct data __user *)arg, sizeof(struct data)))
                    return -EFAULT;

                mutex_lock(&q_dev.lock);
                if (q_dev.size == 0) {
                    mutex_unlock(&q_dev.lock);
                    return -EINVAL;
                }

                // Block if empty
                while (q_dev.count == 0) {
                    mutex_unlock(&q_dev.lock);
                    if (wait_event_interruptible(q_dev.read_queue, q_dev.count > 0)) {
                        return -ERESTARTSYS;
                    }
                    mutex_lock(&q_dev.lock);
                }

                // Determine how much to pop
                int to_pop = (user_data.length < q_dev.count) ? user_data.length : q_dev.count;
                temp_buf = kmalloc(to_pop, GFP_KERNEL);
                if (!temp_buf) {
                    mutex_unlock(&q_dev.lock);
                    return -ENOMEM;
                }

                for (i = 0; i < to_pop; i++) {
                    temp_buf[i] = q_dev.buffer[q_dev.tail];
                    q_dev.tail = (q_dev.tail + 1) % q_dev.size;
                    q_dev.count--;
                }

                mutex_unlock(&q_dev.lock);

                if (copy_to_user(user_data.data, temp_buf, to_pop)) {
                    kfree(temp_buf);
                    return -EFAULT;
                }
                
                // Update length to actual popped bytes
                if (copy_to_user(&((struct data __user *)arg)->length, &to_pop, sizeof(int))) {
                    kfree(temp_buf);
                    return -EFAULT;
                }

                kfree(temp_buf);
                wake_up_interruptible(&q_dev.write_queue);
                break;
            }

        default:
            return -ENOTTY;
    }

    return ret;
}

static struct file_operations q_fops = {
    .owner = THIS_MODULE,
    .open = q_open,
    .release = q_release,
    .unlocked_ioctl = q_ioctl,
};

static int __init q_init(void) {
    if (alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME) < 0)
        return -1;

    q_class = class_create(CLASS_NAME);
    if (IS_ERR(q_class)) {
        unregister_chrdev_region(dev_num, 1);
        return PTR_ERR(q_class);
    }

    if (device_create(q_class, NULL, dev_num, NULL, DEVICE_NAME) == NULL) {
        class_destroy(q_class);
        unregister_chrdev_region(dev_num, 1);
        return -1;
    }

    cdev_init(&q_cdev, &q_fops);
    if (cdev_add(&q_cdev, dev_num, 1) < 0) {
        device_destroy(q_class, dev_num);
        class_destroy(q_class);
        unregister_chrdev_region(dev_num, 1);
        return -1;
    }

    mutex_init(&q_dev.lock);
    init_waitqueue_head(&q_dev.read_queue);
    init_waitqueue_head(&q_dev.write_queue);
    q_dev.buffer = NULL;
    q_dev.size = 0;
    q_dev.count = 0;

    pr_info("Queue driver loaded\n");
    return 0;
}

static void __exit q_exit(void) {
    cdev_del(&q_cdev);
    device_destroy(q_class, dev_num);
    class_destroy(q_class);
    unregister_chrdev_region(dev_num, 1);
    kfree(q_dev.buffer);
    pr_info("Queue driver unloaded\n");
}

module_init(q_init);
module_exit(q_exit);
