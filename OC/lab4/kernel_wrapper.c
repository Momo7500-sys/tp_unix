#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/mutex.h>
#include <linux/atomic.h>
#include "logic.hpp"

#define PROC_FILENAME "tsulab"
#define BUFFER_SIZE 256
#define NUM_TASKS 5
#define MAX_CONCURRENT_WORKS 2

MODULE_LICENSE("GPL");
MODULE_AUTHOR("TSU Student");
MODULE_DESCRIPTION("Lab 4: Workqueue kernel module with C++ logic");

struct tsulab_work {
    struct work_struct work;
    struct task_params params;
};

static struct proc_dir_entry *proc_file;
static struct workqueue_struct *tsulab_wq;
static struct tsulab_work *tasks;
static DEFINE_MUTEX(stats_lock);
static atomic_t module_unloading = ATOMIC_INIT(0);

static void tsulab_work_handler(struct work_struct *work) {
    struct tsulab_work *twork = container_of(work, struct tsulab_work, work);
    int step;
    bool aborted = false;

    for (step = 1; step <= twork->params.total_steps; step++) {
        if (atomic_read(&module_unloading)) {
            aborted = true;
            break;
        }

        printk(KERN_INFO "[tsulab] Задача #%d: этап %d из %d (пауза %u мс)\n",
               twork->params.id, step, twork->params.total_steps, twork->params.step_delay_ms);

        msleep(twork->params.step_delay_ms);

        mutex_lock(&stats_lock);
        record_step_done();
        mutex_unlock(&stats_lock);
    }

    mutex_lock(&stats_lock);
    record_task_finished(aborted);
    mutex_unlock(&stats_lock);

    if (aborted) {
        printk(KERN_INFO "[tsulab] Задача #%d прервана при выгрузке модуля\n", twork->params.id);
    } else {
        printk(KERN_INFO "[tsulab] Задача #%d полностью завершена\n", twork->params.id);
    }
}

static ssize_t tsulab_read(struct file *file, char __user *user_buffer, size_t count, loff_t *pos) {
    char kbuf[BUFFER_SIZE];
    int len;

    if (*pos > 0) {
        return 0;
    }

    mutex_lock(&stats_lock);
    len = format_status_message(kbuf, BUFFER_SIZE);
    mutex_unlock(&stats_lock);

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
    int i;
    unsigned int rand_val;

    atomic_set(&module_unloading, 0);
    init_logic(NUM_TASKS);

    proc_file = proc_create(PROC_FILENAME, 0444, NULL, &tsulab_fops);
    if (!proc_file) {
        return -ENOMEM;
    }

    tsulab_wq = alloc_workqueue("tsulab_wq", WQ_UNBOUND, MAX_CONCURRENT_WORKS);
    if (!tsulab_wq) {
        proc_remove(proc_file);
        return -ENOMEM;
    }

    tasks = kcalloc(NUM_TASKS, sizeof(struct tsulab_work), GFP_KERNEL);
    if (!tasks) {
        destroy_workqueue(tsulab_wq);
        proc_remove(proc_file);
        return -ENOMEM;
    }

    printk(KERN_INFO "Welcome to the Tomsk State University\n");

    for (i = 0; i < NUM_TASKS; i++) {
        get_random_bytes(&rand_val, sizeof(rand_val));
        generate_task_params(i, rand_val, &tasks[i].params);

        INIT_WORK(&tasks[i].work, tsulab_work_handler);
        queue_work(tsulab_wq, &tasks[i].work);
    }

    return 0;
}

static void __exit tsulab_exit(void) {
    int i;
    int completed, cancelled, total;

    atomic_set(&module_unloading, 1);

    for (i = 0; i < NUM_TASKS; i++) {
        if (cancel_work_sync(&tasks[i].work)) {
            mutex_lock(&stats_lock);
            record_task_finished(true);
            mutex_unlock(&stats_lock);
            printk(KERN_INFO "[tsulab] Задача #%d отменена до начала выполнения\n", tasks[i].params.id);
        }
    }

    flush_workqueue(tsulab_wq);
    destroy_workqueue(tsulab_wq);

    kfree(tasks);
    proc_remove(proc_file);

    get_final_stats(&completed, &cancelled, &total);
    printk(KERN_INFO "[tsulab] Итог: всего задач=%d, завершено=%d, отменено=%d\n",
           total, completed, cancelled);
    printk(KERN_INFO "Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
