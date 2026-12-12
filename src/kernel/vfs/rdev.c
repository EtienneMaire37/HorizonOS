#include <vfs/rdev.h>

dev_t vfs_generate_rdev(void)
{
    static dev_t num = 1;
    return num++;
}

