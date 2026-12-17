#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/highmem.h>
#include <linux/string.h>

#define DEVICE_NAME "myzero"
#define SECTOR_SIZE 512
#define DISK_SECTORS 204800 // Виртуальный размер: 100 МБ (204800 * 512 байт)

static int major_num = 0;
static struct gendisk *myzero_disk = NULL;
static struct blk_mq_tag_set tag_set;

/*
 * Синхронный обработчик очереди запросов (blk-mq).
 * Вызывается ядром при поступлении запроса ввода-вывода.
 */
static blk_status_t myzero_queue_rq(struct blk_mq_hw_ctx *hctx,
                                    const struct blk_mq_queue_data *bd)
{
    struct request *rq = bd->rq;
    struct bio_vec bvec;
    struct req_iterator iter;

    blk_mq_start_request(rq);

    /* Разрешаем только операцию чтения */
    if (req_op(rq) != REQ_OP_READ) {
        blk_mq_end_request(rq, BLK_STS_IOERR);
        return BLK_STS_OK;
    }

    /* Проходим по всем сегментам памяти запроса и заполняем их нулями */
    rq_for_each_segment(bvec, rq, iter) {
        void *buffer = kmap_local_page(bvec.bv_page);
        memset(buffer + bvec.bv_offset, 0, bvec.bv_len);
        kunmap_local(buffer);
    }

    /* Синхронно завершаем запрос */
    blk_mq_end_request(rq, BLK_STS_OK);
    return BLK_STS_OK;
}

static const struct blk_mq_ops myzero_mq_ops = {
    .queue_rq = myzero_queue_rq,
};

static const struct block_device_operations myzero_fops = {
    .owner = THIS_MODULE,
};

static int __init myzero_init(void)
{
    int ret;

    /* 1. Регистрация старшего номера (major) блочного устройства */
    major_num = register_blkdev(0, DEVICE_NAME);
    if (major_num < 0) {
        pr_err("myzero: не удалось зарегистрировать блочное устройство\n");
        return major_num;
    }

    /* 2. Настройка структуры blk_mq_tag_set */
    memset(&tag_set, 0, sizeof(tag_set));
    tag_set.ops = &myzero_mq_ops;
    tag_set.nr_hw_queues = 1;
    tag_set.queue_depth = 128;
    tag_set.numa_node = NUMA_NO_NODE;
    tag_set.cmd_size = 0;
    tag_set.flags = BLK_MQ_F_SHOULD_MERGE;

    ret = blk_mq_alloc_tag_set(&tag_set);
    if (ret) {
        pr_err("myzero: ошибка blk_mq_alloc_tag_set\n");
        goto err_unregister;
    }

    /* 3. Выделение диска и привязка очереди запросов */
    myzero_disk = blk_mq_alloc_disk(&tag_set, NULL, NULL);
    if (IS_ERR(myzero_disk)) {
        ret = PTR_ERR(myzero_disk);
        pr_err("myzero: ошибка blk_mq_alloc_disk\n");
        goto err_free_tag_set;
    }

    myzero_disk->major = major_num;
    myzero_disk->first_minor = 0;
    myzero_disk->minors = 1;
    myzero_disk->fops = &myzero_fops;
    snprintf(myzero_disk->disk_name, DISK_NAME_LEN, DEVICE_NAME);
    set_capacity(myzero_disk, DISK_SECTORS);

    /* Помечаем диск как доступный только для чтения на уровне ядра */
    set_disk_ro(myzero_disk, true);

    /* 4. Регистрация диска в системе (появится /dev/myzero) */
    ret = add_disk(myzero_disk);
    if (ret) {
        pr_err("myzero: ошибка add_disk\n");
        goto err_cleanup_disk;
    }

    pr_info("myzero: модуль загружен, устройство /dev/%s готово к работе\n", DEVICE_NAME);
    return 0;

err_cleanup_disk:
    put_disk(myzero_disk);
err_free_tag_set:
    blk_mq_free_tag_set(&tag_set);
err_unregister:
    unregister_blkdev(major_num, DEVICE_NAME);
    return ret;
}

static void __exit myzero_exit(void)
{
    del_gendisk(myzero_disk);
    put_disk(myzero_disk);
    blk_mq_free_tag_set(&tag_set);
    unregister_blkdev(major_num, DEVICE_NAME);
    pr_info("myzero: модуль выгружен\n");
}

module_init(myzero_init);
module_exit(myzero_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Student");
MODULE_DESCRIPTION("Block device emulator for /dev/zero");
