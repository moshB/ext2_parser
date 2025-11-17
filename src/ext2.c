/*
This code was written by Moshe Buyum
Code Reviewed by:
*/

#include <stdio.h>  /* For printf, fprintf */
#include <stdlib.h> /* For malloc, free, exit */
#include <fcntl.h>  /* For open */
#include <unistd.h> /* For close, read, write */
#include <sys/types.h>  /* For ssize_t */
#include <sys/stat.h>   /* For struct stat */
#include <errno.h>  /* For errno */
#include <string.h> /* For memcpy, memset, strlen, strcpy, strcmp, strncmp, strchr */


#include <stddef.h> /* size_t */
#include "../include/ext2.h"
#include "../include/ext2_correct.h"


static char *my_strdup(const char *s)
{
    size_t len = strlen(s) + 1;
    char *d = malloc(len);
    if (d == NULL)
        return NULL;
    memcpy(d, s, len);
    return d;
}
#define strdup my_strdup


#define EXT2_SUPERBLOCK_OFFSET 1024
#define EXT2_SUPERBLOCK_SIZE 1024

struct ext2
{
    int fd;
    struct ext2_super_block sb;/*  */
    unsigned int block_size;/*  */
    unsigned int inodes_per_group;/*  */
    unsigned int inode_size;/*  */
    unsigned int first_data_block;
    unsigned int group_desc_count;
    struct ext2_group_desc *group_desc;
};
/**
 * @brief Reads a block from the EXT2 filesystem.
 *
 * @param fs The EXT2 filesystem to read from.
 * @param block_num The block number to read.
 * @param buf The buffer to read the block into.
 * @return 0 on success, -1 on failure.
 */
static int read_block(const struct ext2 *fs, unsigned int block_num, void *buf)
{
    off_t offset = block_num * fs->block_size;
    if (lseek(fs->fd, offset, SEEK_SET) < 0)
        return -1;
    return read(fs->fd, buf, fs->block_size) == (ssize_t)fs->block_size ? 0 : -1;
}

/**
 * @brief Reads an inode from the EXT2 filesystem.
 *
 * @param fs The EXT2 filesystem to read from.
 * @param inode_num The inode number to read.
 * @param inode Pointer to the inode structure to fill.
 * @return 0 on success, -1 on failure.
 */
static int read_inode(const struct ext2 *fs, unsigned int inode_num, struct ext2_inode *inode)
{
    unsigned int group = (inode_num - 1) / fs->inodes_per_group;
    unsigned int index = (inode_num - 1) % fs->inodes_per_group;
    unsigned int inode_table_block = fs->group_desc[group].bg_inode_table;
    off_t offset = inode_table_block * fs->block_size + index * fs->inode_size;
    if (lseek(fs->fd, offset, SEEK_SET) < 0)
        return -1;
    return read(fs->fd, inode, sizeof(struct ext2_inode)) == sizeof(struct ext2_inode) ? 0 : -1;
}

/**
 * @brief Finds a directory entry by name in a directory inode.
 *
 * @param fs The EXT2 filesystem to search in.
 * @param dir_inode_num The inode number of the directory.
 * @param name The name of the entry to find.
 * @param out_inode Pointer to store the found inode number.
 * @return 0 on success, -1 if not found or on error.
 */
static int find_dir_entry(const struct ext2 *fs, unsigned int dir_inode_num, const char *name, unsigned int *out_inode)
{
    struct ext2_inode dir_inode;
    char *block;
    int i;
    unsigned int offset;
    int b;
    printf("Hello from dir_entry\n");
    if (read_inode(fs, dir_inode_num, &dir_inode) < 0)
    {
        printf("Hello from dir_entry, read_inode\n");
        return -1;
    }
    printf("i_block contents of inode %u:\n", dir_inode_num);
    for (b = 0; b < EXT2_N_BLOCKS; ++b)
    {
        printf("  i_block[%d] = %u\n", b, dir_inode.i_block[b]);
    }
    block = malloc(fs->block_size);
    if (!block)
    {
        printf("Hello from dir_entry, if !block\n");
        return -1;
    }
    for (i = 0; i < EXT2_NDIR_BLOCKS; ++i)
    {
        if (dir_inode.i_block[i] == 0)
            continue;
        if (read_block(fs, dir_inode.i_block[i], block) < 0)
            continue;
        offset = 0;
        while (offset < fs->block_size)
        {
            struct ext2_dir_entry_2 *entry = (struct ext2_dir_entry_2 *)(block + offset);

            /* Break if rec_len is clearly invalid */
            if (entry->rec_len < 8 || offset + entry->rec_len > fs->block_size)
            {
                printf("Invalid rec_len: %u at offset %u — breaking.\n", entry->rec_len, offset);
                break;
            }

            printf("Entry: inode=%u, name_len=%u, rec_len=%u, name='%.*s'\n",
                   entry->inode,
                   entry->name_len,
                   entry->rec_len,
                   entry->name_len,
                   entry->name);

            if (entry->inode &&
                entry->name_len == strlen(name) &&
                memcmp(entry->name, name, entry->name_len) == 0)
            {
                printf("Matched entry: '%.*s'\n", entry->name_len, entry->name);
                *out_inode = entry->inode;
                free(block);
                return 0;
            }

            offset += entry->rec_len;
        }
    }
    printf("Hello from dir_entry, before free\n");
    free(block);
    return -1;
}



/*
Description: Opens the file system located at the given device path in RAW format.
Return value: A pointer to the opened file system on success, or NULL on failure.
Arguments:
    device - The path of the device.
*/
ext2_t *EXT2OpenFS(const char *device)
{
    int fd;
    struct ext2_super_block sb;
    struct ext2 *fs;
    size_t desc_bytes;
    off_t desc_off;
    fd = open(device, O_RDWR);
    if (fd < 0)
        return NULL;
    if (lseek(fd, EXT2_SUPERBLOCK_OFFSET, SEEK_SET) < 0 ||
        read(fd, &sb, sizeof(sb)) != sizeof(sb) ||
        sb.s_magic != EXT2_SUPER_MAGIC)
    {
        close(fd);
        return NULL;
    }
    fs = calloc(1, sizeof(struct ext2));
    if (!fs)
    {
        close(fd);
        return NULL;
    }
    fs->fd = fd;
    fs->sb = sb;
    fs->block_size = EXT2_BLOCK_SIZE(&sb);
    fs->inodes_per_group = sb.s_inodes_per_group;
    fs->inode_size = EXT2_INODE_SIZE(&sb);
    fs->first_data_block = sb.s_first_data_block;
    fs->group_desc_count = (sb.s_blocks_count + sb.s_blocks_per_group - 1) / sb.s_blocks_per_group;
    desc_bytes = fs->group_desc_count * sizeof(struct ext2_group_desc);
    fs->group_desc = malloc(desc_bytes);
    if (!fs->group_desc)
    {
        close(fd);
        free(fs);
        return NULL;
    }
    desc_off = (sb.s_first_data_block + 1) * EXT2_BLOCK_SIZE(&sb);
    if (lseek(fd, desc_off, SEEK_SET) < 0 ||
        read(fd, fs->group_desc, desc_bytes) != (ssize_t)desc_bytes)
    {
        close(fd);
        free(fs->group_desc);
        free(fs);
        return NULL;
    }
    return fs;
}




/*
Description: Closes the given file system.
Return value: 0 on success, or -1 on failure.
Arguments:
    fs - The file system to close.
*/
int EXT2CloseFS(ext2_t *fs)
{
    if (!fs)
        return -1;
    close(fs->fd);
    free(fs->group_desc);
    free(fs);
    return 0;

}

/*
Description: Retrieves the inode number of the file located at the given path in the specified file system.
Return value: The inode number of the file on success, or -1 on failure.
Arguments:
    fs - The file system to search for the file.
    path - The path of the file to find. format:"/xx/xx/xx".
*/
int EXT2GetFileInode(ext2_t *fs, const char *path)
{
    unsigned int inode;
    char *path_copy;
    char *token;
    if (!fs || !path || path[0] != '/')
        return -1;
    inode = EXT2_ROOT_INO;
    path_copy = strdup(path);
    if (!path_copy)
        return -1;
    token = strtok(path_copy, "/");
    while (token)
    {
        if (find_dir_entry(fs, inode, token, &inode) < 0)
        {
            free(path_copy);
            return -1;
        }
        token = strtok(NULL, "/");
    }
    free(path_copy);
    return inode;

}

/*
Description: Reads the specified number of bytes from the file with the given inode number in the specified file system.
Return value: A pointer to the buffer containing the file contents on success, or NULL on failure.
Arguments:
    fs - The file system containing the file.
    inode_num - The inode number of the file to read from.
    buffer - The buffer to read the file contents into.
    bytes_to_read - The number of bytes to read from the file.
*/
void *EXT2ReadBytes(const ext2_t *fs, int inode_num, void *buffer, size_t bytes_to_read)
{
    struct ext2_inode inode;
    size_t total_read;
    char *buf;
    int i;
    if (!fs || inode_num < 1 || !buffer)
        return NULL;
    if (read_inode(fs, inode_num, &inode) < 0)
        return NULL;
    total_read = 0;
    buf = buffer;
    for (i = 0; i < EXT2_NDIR_BLOCKS && total_read < bytes_to_read; ++i)
    {
        char *block;
        size_t to_copy;
        if (inode.i_block[i] == 0)
            break;
        block = malloc(fs->block_size);
        if (!block)
            return NULL;
        if (read_block(fs, inode.i_block[i], block) < 0)
        {
            free(block);
            return NULL;
        }
        to_copy = fs->block_size;
        if (total_read + to_copy > bytes_to_read)
            to_copy = bytes_to_read - total_read;
        memcpy(buf + total_read, block, to_copy);
        total_read += to_copy;
        free(block);
    }
    return buffer;
}

/*
Description: Returns the size of the file with the given inode number in the specified EXT2 file system.
Return value: The size of the file in bytes on success, or -1 on failure.
Arguments:
    fs - The EXT2 file system containing the file.
    inode_num - The inode number of the file to retrieve the size of.
*/
int EXT2GetFileSize(const ext2_t *fs, const int inode_num)
{
    struct ext2_inode inode;
    if (!fs || inode_num < 1)
        return -1;
    if (read_inode(fs, inode_num, &inode) < 0)
        return -1;
    return inode.i_size;
}


/*
Description: Changes the mode of the specified file in the specified file system.
Return value: 0 on success, or -1 on failure.
Arguments:
    fs - The file system containing the file.
    file_inode - The inode number of the file to modify.
    new_mod - The new mode for the file. format:"xxx" or "xxxx".
*/
int EXT2Chmod(ext2_t *fs, int file_inode, size_t new_mode)
{
    struct ext2_inode inode;
    unsigned int group;
    unsigned int index;
    unsigned int inode_table_block;
    off_t offset;
    unsigned short i_mode = (unsigned short)new_mode;
    if (!fs || file_inode < 1)
        return -1;

    group = (file_inode - 1) / fs->inodes_per_group;
    index = (file_inode - 1) % fs->inodes_per_group;
    inode_table_block = fs->group_desc[group].bg_inode_table;
    offset = inode_table_block * fs->block_size + index * fs->inode_size;

    
    if (read_inode(fs, file_inode, &inode) < 0)
        return -1;
    
    inode.i_mode = (inode.i_mode & 0xF000) | (0x0FFF & i_mode);
    if (lseek(fs->fd, offset, SEEK_SET) < 0)
        return -1;
    
    if (write(fs->fd, &inode, sizeof(inode)) != sizeof(inode))
    {
        return -1;
    }

    printf("%d\n", inode.i_mode & 0x0FFF);

    return 0;
}
