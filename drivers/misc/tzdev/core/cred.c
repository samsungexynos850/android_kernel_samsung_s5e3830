/*
 * Copyright (C) 2019 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/cred.h>
#include <linux/crypto.h>
#include <linux/errno.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/pid.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <crypto/sha.h>

#include "tzdev_internal.h"
#include "core/cred.h"
#include "core/log.h"
#include "core/subsystem.h"
#include "core/sysdep.h"

static const uint8_t kernel_client_hash[CRED_HASH_SIZE] = {
	0x49, 0x43, 0x54, 0xd8, 0x88, 0x45, 0x37, 0xaa,
	0x95, 0xff, 0x73, 0x57, 0x22, 0x07, 0xc9, 0x01,
	0x60, 0x09, 0x57, 0x37, 0xe5, 0x42, 0x6c, 0x5f,
	0xfa, 0x94, 0x79, 0x6b, 0xc9, 0x37, 0x39, 0x7e
};

#if defined(CONFIG_TZDEV_CRED_ELF_HASH)
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);

struct cred_cache_entry {
	struct list_head link;
	struct pid *pid;
	dev_t dev;
	unsigned long ino;
	uint8_t hash[SHA256_DIGEST_SIZE];
};

static LIST_HEAD(cred_cache);
static DEFINE_MUTEX(cred_cache_mutex);

static int tz_crypto_file_sha256(uint8_t hash[SHA256_DIGEST_SIZE], struct file *file)
{
	struct crypto_shash *tfm;
	loff_t i_size = i_size_read(file_inode(file));
	loff_t offset = 0;
	ssize_t len;
	char *buf;
	int ret;

	buf = kmalloc(PAGE_SIZE, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	tfm = crypto_alloc_shash("sha256", 0, 0);
	if (IS_ERR(tfm)) {
		ret = PTR_ERR(tfm);
		goto out_free_buf;
	}

	{
		SHASH_DESC_ON_STACK(desc, tfm);
		sysdep_shash_desc_init(desc, tfm);

		ret = crypto_shash_init(desc);

		while (!ret && offset < i_size) {
			len = kernel_read(file, buf, PAGE_SIZE, &offset);
			if (len <= 0) {
				ret = len ? len : -EIO;
				break;
			}

			ret = crypto_shash_update(desc, buf, len);
		}

		if (!ret)
			ret = crypto_shash_final(desc, hash);

		shash_desc_zero(desc);
	}

	crypto_free_shash(tfm);
out_free_buf:
	kfree(buf);

	return ret;
}

/* Drop the entries of exited processes, only the cache still refers to their pid. */
static void tz_cred_cache_prune(void)
{
	struct cred_cache_entry *entry, *tmp;

	list_for_each_entry_safe(entry, tmp, &cred_cache, link) {
		if (sysdep_pid_refcount_read(entry->pid) == 1) {
			list_del(&entry->link);
			put_pid(entry->pid);
			kfree(entry);
		}
	}
}

static int tz_cred_get_hash(uint8_t hash[SHA256_DIGEST_SIZE])
{
	struct cred_cache_entry *entry;
	struct pid *pid = task_tgid(current);
	struct file *exe_file;
	struct inode *inode;
	int ret = 0;

	exe_file = get_mm_exe_file(current->mm);
	if (!exe_file) {
		log_error(tzdev_cred, "mm has no associated executable file\n");
		return -ENOENT;
	}
	inode = file_inode(exe_file);

	mutex_lock(&cred_cache_mutex);

	/* The inode is compared as well since exec() keeps the pid. */
	list_for_each_entry(entry, &cred_cache, link) {
		if (entry->pid == pid && entry->dev == inode->i_sb->s_dev &&
				entry->ino == inode->i_ino) {
			memcpy(hash, entry->hash, SHA256_DIGEST_SIZE);
			goto out_unlock;
		}
	}

	ret = tz_crypto_file_sha256(hash, exe_file);
	if (ret) {
		log_error(tzdev_cred, "Failed to calculate hash, error=%d\n", ret);
		goto out_unlock;
	}

	tz_cred_cache_prune();

	/* Failure to cache the hash is not critical. */
	entry = kmalloc(sizeof(*entry), GFP_KERNEL);
	if (entry) {
		entry->pid = get_pid(pid);
		entry->dev = inode->i_sb->s_dev;
		entry->ino = inode->i_ino;
		memcpy(entry->hash, hash, SHA256_DIGEST_SIZE);
		list_add(&entry->link, &cred_cache);
	}

out_unlock:
	mutex_unlock(&cred_cache_mutex);
	fput(exe_file);

	return ret;
}
#else /* CONFIG_TZDEV_CRED_ELF_HASH */
static int tz_crypto_path_sha256(uint8_t hash[SHA256_DIGEST_SIZE], char *path, size_t len)
{
	struct crypto_shash *tfm;
	int ret = 0;

	tfm = crypto_alloc_shash("sha256", 0, 0);
	if (IS_ERR(tfm)) {
		ret = PTR_ERR(tfm);
		return ret;
	}

	{
		SHASH_DESC_ON_STACK(desc, tfm);
		sysdep_shash_desc_init(desc, tfm);

		ret = crypto_shash_init(desc);
		if (ret < 0)
			goto out_free_tfm;

		ret = crypto_shash_update(desc, path, len);
		if (!ret)
			crypto_shash_final(desc, hash);

		shash_desc_zero(desc);
	}

out_free_tfm:
	crypto_free_shash(tfm);

	return ret;
}

static int tz_cred_get_hash(uint8_t hash[SHA256_DIGEST_SIZE])
{
	char *buf;
	char *path;
	size_t len;
	struct file *exe_file;
	struct task_struct *task = current;
	struct mm_struct *mm = task->mm;
	int ret = 0;

	buf = kmalloc(PATH_MAX, GFP_KERNEL);
	if (!buf) {
		log_error(tzdev_cred, "Failed to allocate path buffer\n");
		return -ENOMEM;
	}
	
	exe_file = get_mm_exe_file(current->mm);
	if (!exe_file) {
		log_error(tzdev_cred, "mm has no associated executable file\n");
		ret = -ENOENT;
		goto out_free_buf;
	}

	sysdep_mm_down_read(mm);

	path = d_path(&exe_file->f_path, buf, PATH_MAX);

	sysdep_mm_up_read(mm);
	fput(exe_file);

	if (IS_ERR(path)) {
		log_error(tzdev_cred, "Failed to get path\n");
		ret = PTR_ERR(path);
		goto out_free_buf;
	}

	log_debug(tzdev_cred, "Executable file path=%s", path);

	len = strlen(path);

	ret = tz_crypto_path_sha256(hash, path, len);
	if (ret)
		log_error(tzdev_cred, "Failed to calculate hash\n");

out_free_buf:
	kfree(buf);

	return ret;
}
#endif /* CONFIG_TZDEV_CRED_ELF_HASH */

static int tz_format_cred_user(struct tz_cred *cred)
{
	uint8_t hash[SHA256_DIGEST_SIZE];
	int ret;

	ret = tz_cred_get_hash(hash);
	if (ret)
		return ret;

	memcpy(&cred->hash, hash, SHA256_DIGEST_SIZE);

	cred->pid = current->tgid;
	cred->uid = __kuid_val(current_uid());
	cred->gid = __kgid_val(current_gid());

	return 0;
}

static int tz_format_cred_kernel(struct tz_cred *cred)
{
	cred->pid = current->real_parent->pid;
	cred->uid = __kuid_val(current_uid());
	cred->gid = __kgid_val(current_gid());

	memcpy(&cred->hash, &kernel_client_hash, SHA256_DIGEST_SIZE);

	return 0;
}

int tz_format_cred(struct tz_cred *cred)
{
	BUILD_BUG_ON(sizeof(pid_t) != sizeof(cred->pid));
	BUILD_BUG_ON(sizeof(uid_t) != sizeof(cred->uid));
	BUILD_BUG_ON(sizeof(gid_t) != sizeof(cred->gid));

	return current->mm ? tz_format_cred_user(cred) : tz_format_cred_kernel(cred);
}
