#include <stdlib.h>
#include <vfs/inode_ref.h>
#include <vfs/mountpoint.h>
#include <vfs/inode.h>

DEFINE_REFCOUNT_IMPL(inode, ___inode_create, ___inode_free, inode_create_params_t)

inode_t* ___inode_create(inode_create_params_t params)
{
    ASSERT(params.st);
    inode_t* newn = calloc(1, sizeof(inode_t));
    if (!newn) return NULL;
    newn->st = *params.st;
    newn->st.st_nlink = 0;
    newn->lock = SPINLOCK_NOINT_INIT;
    newn->fs_specific = params.fs_specific;
    newn->free_fs_specific_data = params.free_fs_specific_data;
    newn->mountpoint = mountpoint_dup_strong_ref(params.mp);
    newn->isatty = params.isatty;

    if (params.mp.ptr)
    {
        newn->read = params.mp.ptr->ptr->read;
        newn->write = params.mp.ptr->ptr->write;
    }
    if (params.read)
        newn->read = params.read;
    if (params.write)
        newn->write = params.write;
    return newn;
}
void ___inode_free(inode_strong_ref_t node)
{
    inode_t* inode = node.ptr->ptr;
    if (inode->free_fs_specific_data) inode->free_fs_specific_data(inode->fs_specific);
    mountpoint_delete_strong_ref(&inode->mountpoint);
    free(inode);
}

