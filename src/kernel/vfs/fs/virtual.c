#include <vfs/fs/virtual.h>
#include <vfs/inode.h>
#include <vfs/mountpoint.h>
#include <abi-bits/errno.h>
#include <limits.h>
#include <string.h>

ino_t virtfs_generate_ino(void)
{
    static _Atomic ino_t num = 1;
    return num++;
}

int virtfs_explore(vnode_strong_ref_t vnode)
{
    char path[PATH_MAX];
    vfs_get_relative_path_to_node_from_mountpoint(vnode, path, sizeof(path));
    int _errno;
    // We can safely assume the top mountpoint is the current one because the node is exploration locked
    mountpoint_strong_ref_t mp = inode_stack_top_mountpoint(&vnode.ptr->ptr->inodes);
    vnode_strong_ref_t root = { mp.ptr->ptr->data };
    vnode_strong_ref_t node = vfs_get_vnode_from_path(&_errno, 0, 0, path, root, (vnode_strong_ref_t){ NULL }, false);
    if (!node.ptr)
    {
        mountpoint_delete_strong_ref(&mp);
        return _errno;
    }
    vnode_move_reference(&node, children);
    while (node.ptr)
    {
        inode_strong_ref_t inode = inode_stack_top_inode(&node.ptr->ptr->inodes);
        vfs_add_new_child_node(vnode, node.ptr->ptr->name, &inode.ptr->ptr->st, NULL, NULL);
        inode_delete_strong_ref(&inode);
        vnode_move_reference(&node, next);
    }
    mountpoint_delete_strong_ref(&mp);
    
    return 0;
}

ssize_t virtfs_read(inode_strong_ref_t inode, void* buf, size_t count, off_t offset)
{
    (void)inode;
    (void)buf;
    (void)count;
    (void)offset;
    return -ENOSYS;
}
ssize_t virtfs_write(inode_strong_ref_t inode, void* buf, size_t count, off_t offset)
{
    (void)inode;
    (void)buf;
    (void)count;
    (void)offset;
    return -ENOSYS;
}
int virtfs_create(const char* name, vnode_strong_ref_t parent, struct stat* st, void** data, void (**free_data)(void*))
{
    (void)data;
    (void)free_data;
    char path[PATH_MAX];
    vfs_get_relative_path_to_node_from_mountpoint(parent, path, sizeof(path));
    int _errno;
    mountpoint_strong_ref_t mp = inode_stack_top_mountpoint(&parent.ptr->ptr->inodes);
    vnode_strong_ref_t root = { mp.ptr->ptr->data };
    mountpoint_delete_strong_ref(&mp);
    vnode_strong_ref_t node = vfs_get_vnode_from_path(&_errno, 0, 0, path, root, (vnode_strong_ref_t){ NULL }, false);
    if (!node.ptr) return _errno;
    st->st_ino = virtfs_generate_ino();
    vfs_add_new_child_node(node, name, st, NULL, NULL);
    vnode_delete_strong_ref(&node);
    return 0;
}

void virtfs_flush(vnode_strong_ref_t vnode)
{
    (void)vnode;
}
vnode_counter_t* virtfs_create_data()
{
    struct stat st = {0};
    st.st_mode = S_IFDIR;

    inode_strong_ref_t inode = inode_create((inode_create_params_t){ &st, NULL, NULL, (mountpoint_strong_ref_t){ NULL }, false, NULL, NULL });
    vnode_strong_ref_t ref = vnode_create((vnode_create_params_t){ "virtfs_root", inode });
    inode_delete_strong_ref(&inode);
    return ref.ptr;
}
void virtfs_free_data(void* node_ref)
{
    if (!node_ref) return;
    vnode_strong_ref_t ref = { node_ref };
    vfs_unload_children(ref);
    vnode_delete_strong_ref(&ref);
}

inode_strong_ref_t virtfs_create_root_inode(mountpoint_strong_ref_t mp)
{
    struct stat st;
    st.st_atim = (struct timespec){ 0, 0 };
    st.st_ctim = (struct timespec){ 0, 0 };
    st.st_mtim = (struct timespec){ 0, 0 };
    st.st_blksize = 4096;
    st.st_blocks = 0;
    st.st_rdev = 0;

    st.st_gid = 0;
    st.st_uid = 0;

    st.st_ino = virtfs_generate_ino();
    st.st_mode = 0755 | S_IFDIR;

    st.st_nlink = 1;
    st.st_size = 0;

    inode_strong_ref_t inode = inode_create((inode_create_params_t){ &st, NULL, NULL, mp, false, NULL, NULL });
    if (!inode.ptr) return inode;
    inode.ptr->ptr->st.st_nlink = 1;
    return inode;
}
