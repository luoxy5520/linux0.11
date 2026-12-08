/*
 *  linux/fs/file_table.c
 *
 *  (C) 1991  Linus Torvalds
 */

#include <linux/fs.h>

// file_table是一个数组，里面的元素是file类型，file类型里面有一个指针f_inode，指向inode_table数组中的一个元素m_inode类型
//sys_open函数返回的是文件句柄，就是filp数组的偏移，索引下标值
struct file file_table[NR_FILE];
//file_table可以重复，也就是多个进程filp指向同一个filetable，但是filetable指向的inode是不可以重复的
