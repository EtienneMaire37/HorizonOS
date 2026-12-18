#include <vfs/fs/console.h>
// #include <multitasking/multitasking.h>
// #include <multitasking/queue.h>
#include <terminal/textio.h>
#include <unistd.h>
#include <abi-bits/errno.h>

ssize_t console_read(inode_strong_ref_t node, void* buf, size_t count, off_t off)
{
    (void)node;
    (void)off;
    if (count == 0)
        return 0;
    (void)buf;
    return -ENOSYS;
}
ssize_t console_write(inode_strong_ref_t node, void* buf, size_t count, off_t off)
{
    (void)node;
    (void)off;
    return write(STDOUT_FILENO, buf, count);
}
