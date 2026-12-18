#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/ktime.h>
#include "logic.hpp"

#define PROC_FILENAME "tsulab"
#define BUFFER_SIZE 256

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student TSU");
MODULE_DESCRIPTION("Lab 3: /proc/tsulab kernel module");

static struct proc_dir_entry *proc_file;

static ssize_t tsulab_read(struct file *file, char __user *user_buffer, size_t count, loff_t *pos) {
    char kbuf[BUFFER_SIZE];
    int len;
    time64_t now;

    if (*pos > 0) {
        return 0;
    }

    now = ktime_get_real_seconds();

    len = generate_proc_message(kbuf, BUFFER_SIZE, (long)now);
    if (len < 0) {
        return -EFAULT;
    }

    if (count < len) {
        return -EINVAL;
    }

    if (copy_to_user(user_buffer, kbuf, len)) {
        return -EFAULT;
    }

    *pos += len;
    return len;
}

static const struct proc_ops tsulab_fops = {
    .proc_read = tsulab_read,
};

static int __init tsulab_init(void) {
    proc_file = proc_create(PROC_FILENAME, 0444, NULL, &tsulab_fops);
    if (!proc_file) {
        pr_err("Ошибка создания файла /proc/%s\n", PROC_FILENAME);
        return -ENOMEM;
    }

    printk(KERN_INFO "Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void) {
    proc_remove(proc_file);
    printk(KERN_INFO "Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
