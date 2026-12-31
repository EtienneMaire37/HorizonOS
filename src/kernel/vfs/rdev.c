#include <vfs/rdev.h>

dev_t vfs_generate_rdev(void)
{
    static _Atomic dev_t num = 1;
    return num++;
}

