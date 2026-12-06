// SPDX-License-Identifier: GPL-2.0
#include <linux/bio.h>
#include <linux/blk-mq.h>
#include <linux/blkdev.h>
#include <linux/init.h>
#include <linux/module.h>

#define ZERO_DISK_NAME "tsuzero"
#define ZERO_DISK_SECTORS (16 * 1024 * 1024 / SECTOR_SIZE)
#define ZERO_QUEUE_DEPTH 32

static struct blk_mq_tag_set zero_tags;
static struct gendisk *zero_disk;

static blk_status_t zero_queue_rq(struct blk_mq_hw_ctx *ctx,
				 const struct blk_mq_queue_data *data)
{
	struct request *req = data->rq;
	struct bio *bio;
	blk_status_t status = BLK_STS_NOTSUPP;

	blk_mq_start_request(req);
	if (req_op(req) == REQ_OP_READ) {
		for (bio = req->bio; bio; bio = bio->bi_next)
			zero_fill_bio(bio);
		status = BLK_STS_OK;
	}
	blk_mq_end_request(req, status);
	return BLK_STS_OK;
}

static const struct blk_mq_ops zero_queue_ops = {
	.queue_rq = zero_queue_rq,
};

static const struct block_device_operations zero_disk_ops = {
	.owner = THIS_MODULE,
};

static int __init zero_init(void)
{
	int error;

	error = blk_mq_alloc_sq_tag_set(&zero_tags, &zero_queue_ops,
					 ZERO_QUEUE_DEPTH, 0);
	if (error)
		return error;

	zero_disk = blk_mq_alloc_disk(&zero_tags, NULL, NULL);
	if (IS_ERR(zero_disk)) {
		error = PTR_ERR(zero_disk);
		goto free_tags;
	}

	zero_disk->fops = &zero_disk_ops;
	zero_disk->flags |= GENHD_FL_NO_PART;
	strscpy(zero_disk->disk_name, ZERO_DISK_NAME,
		sizeof(zero_disk->disk_name));
	set_capacity(zero_disk, ZERO_DISK_SECTORS);
	set_disk_ro(zero_disk, true);
	/* With major unset, the block layer assigns the device number. */
	error = add_disk(zero_disk);
	if (!error)
		return 0;

	put_disk(zero_disk);
free_tags:
	blk_mq_free_tag_set(&zero_tags);
	return error;
}

static void __exit zero_exit(void)
{
	del_gendisk(zero_disk);
	put_disk(zero_disk);
	blk_mq_free_tag_set(&zero_tags);
}

module_init(zero_init);
module_exit(zero_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only block device that returns zeroes");
