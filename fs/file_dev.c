/*
 *  linux/fs/file_dev.c
 *
 *  (C) 1991  Linus Torvalds
 */

#include <errno.h>
#include <fcntl.h>

#include <linux/sched.h>
#include <linux/kernel.h>
#include <asm/segment.h>

#define MIN(a,b) (((a)<(b))?(a):(b))
#define MAX(a,b) (((a)>(b))?(a):(b))

int file_read(struct m_inode * inode, struct file * filp, char * buf, int count)
{
	int left,chars,nr;
	struct buffer_head * bh;

	if ((left=count)<=0)
		return 0;
	while (left) {
		//给定inode指针和逻辑块号，返回对应的物理块（数据块）号，如果没有对应的物理块号，则返回0
		if (nr = bmap(inode,(filp->f_pos)/BLOCK_SIZE)) {
			//数据块号得到之后，读取数据块到缓冲区，返回缓冲区指针，如果读取失败，则返回NULL
			if (!(bh=bread(inode->i_dev,nr)))
				break;
		} else
			bh = NULL;
			//数据块的模数，得到数据块内的偏移量
		nr = filp->f_pos % BLOCK_SIZE;
		//一次读一个块的内容
		chars = MIN( BLOCK_SIZE-nr , left );
		filp->f_pos += chars;
		left -= chars;
		if (bh) {
			//当前的block的起始的读指针
			char * p = nr + bh->b_data;
			while (chars-->0)
			//跨特权级 p是内核态的指针，buf是用户态的指针，不能直接赋值，需要使用put_fs_byte函数
				put_fs_byte(*(p++),buf++);
			brelse(bh);
		} else {
			//如果没有缓冲区，就把用户态的buf指针指向的内存空间置0
			while (chars-->0)
				put_fs_byte(0,buf++);
		}
	}
	inode->i_atime = CURRENT_TIME;
	return (count-left)?(count-left):-ERROR;
}

int file_write(struct m_inode * inode, struct file * filp, char * buf, int count)
{
	off_t pos;
	int block,c;
	struct buffer_head * bh;
	char * p;
	int i=0;

/*
 * ok, append may not work when many processes are writing at the same time
 * but so what. That way leads to madness anyway.
 */
//是不是在文件尾端续写
	if (filp->f_flags & O_APPEND)
		pos = inode->i_size;
	else
		pos = filp->f_pos;
	while (i<count) {
		//创建一个数据块
		if (!(block = create_block(inode,pos/BLOCK_SIZE)))
			break;
		if (!(bh=bread(inode->i_dev,block)))
			break;
		c = pos % BLOCK_SIZE;
		p = c + bh->b_data;
		//写缓冲区，设置脏位
		bh->b_dirt = 1;
		c = BLOCK_SIZE-c;
		if (c > count-i) c = count-i;
		pos += c;
		if (pos > inode->i_size) {
			inode->i_size = pos;
			inode->i_dirt = 1;
		}
		i += c;
		while (c-->0)
		//写具体的数据
			*(p++) = get_fs_byte(buf++);
		brelse(bh);
	}
	inode->i_mtime = CURRENT_TIME;
	if (!(filp->f_flags & O_APPEND)) {
		filp->f_pos = pos;
		inode->i_ctime = CURRENT_TIME;
	}
	return (i?i:-1);
}
