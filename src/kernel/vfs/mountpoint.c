#include <vfs/mountpoint.h>
#include <vfs/mountpoint_ref.h>
#include <stdlib.h>

DEFINE_REFCOUNT_IMPL(mountpoint, ___mountpoint_create, ___mountpoint_free, mountpoint_create_params_t)

mountpoint_t* ___mountpoint_create(mountpoint_create_params_t params)
{
    (void)params;
    return calloc(1, sizeof(mountpoint_t));
}
void ___mountpoint_free(mountpoint_strong_ref_t mp)
{
    mountpoint_t* mountpoint = mp.ptr->ptr;
    void (*free_data)(void* data) = mountpoint->free_data;
    if (free_data)
        free_data(mountpoint->data);
    vnode_delete_strong_ref(&mountpoint->root);
    vnode_delete_strong_ref(&mountpoint->dev_node);
    free(mountpoint);
}
