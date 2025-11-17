/*
This code was written by Moshe Buyum
Code Reviewed by:
*/

#include "../include/ext2.h"

/* #include "ext2.h" */ /* Your custom ext2.h header */
#include "../include/ext2_correct.h" /* For EXT2_ROOT_INO, EXT2_SUPER_MAGIC etc. */

/* #define TEST_DEVICE_PATH "/dev/ram0" */ /* Path to your EXT2 ramdisk */

#include <stdio.h>              /*for printf*/
#include <stdlib.h>             /*for malloc, free*/
#include <string.h>             /*for memset*/

#define TEST_DISK "ext2.img"      /* ext2 path */
#define TEST_FILE "/dir1/another.txt" /* A file that exists in the ex2 image */
#define BUF_SIZE 4096             /* Size of the buffer to read file contents, 4096 is the default block size */

int main()
{
    int inode;
    int size;
    char *buf;
    ext2_t *fs = EXT2OpenFS(TEST_DISK);
    printf("EXT2_NDIR_BLOCKS = %d\n", EXT2_NDIR_BLOCKS);
    printf("EXT2_N_BLOCKS = %d\n", EXT2_N_BLOCKS);
    if (!fs)
    {
        printf("Failed to open ext2 fs on %s\n", TEST_DISK);
        return 1;
    }
    inode = EXT2GetFileInode(fs, TEST_FILE);
    if (inode < 0)
    {
        printf("File %s not found\n", TEST_FILE);
        EXT2CloseFS(fs);
        return 2;
    }
    size = EXT2GetFileSize(fs, inode);
    if (size < 0)
    {
        printf("Failed to get file size\n");
        EXT2CloseFS(fs);
        return 3;
    }
    printf("File inode: %d, size: %d bytes\n", inode, size);
    buf = malloc(BUF_SIZE);
    if (!buf)
    {
        printf("Memory error\n");
        EXT2CloseFS(fs);
        return 4;
    }
    if(!EXT2Chmod(fs, inode, 1222))
    {
        printf("success change permission\n");
    }
    if (!EXT2ReadBytes(fs, inode, buf, BUF_SIZE))
    {
        printf("Failed to read file contents\n");
        free(buf);
        EXT2CloseFS(fs);
        return 5;
    }
    printf("First %d bytes of file:\n", BUF_SIZE);
    fwrite(buf, 1, BUF_SIZE, stdout);
    printf("\n");
    free(buf);
    
    EXT2CloseFS(fs);
    return 0;
}
