#include <types.h>
#include <syscall.h>
#include <stdio.h>
#include <vfs.h>
#include <malloc.h>

int spawn(const char *path, slot_t *new_process, slot_t *new_thread, slot_t slots[], int nr)
{
    slot_t process = usys_process_create();

    if (process < 0)
    {
        printf("%s: fail to create new_process_cap (ret: %d)\n", __func__, process);
    }

    int fd = vfs_open(path, O_RDONLY, 0);
    struct vfs_stat_t st;
    vfs_fstat(fd, &st);
    printf("fd:%d size:%ld\n", fd, st.st_size);

    size_t buf_size = 1024 * 15;
    const char *binary = (const char *)malloc(buf_size);
    slot_t vmo_code = usys_vmo_create(st.st_size, VMO_DATA);

    for (u64_t off = 0;;)
    {
        u64_t ret = vfs_read(fd, binary, buf_size);
        usys_vmo_write(vmo_code, off, binary, ret);
        if (ret != buf_size)
            break;
        off += ret;
    }
    usys_vmo_read(vmo_code, 0, binary, buf_size);

    vfs_close(fd);
    free(binary);

    slot_t vmo_stack = usys_vmo_create(4096 * 16, VMO_DATA);

    u64_t env = 0;
    usys_vmo_write(vmo_stack, 4096 * 16 - 8, &env, 8);
    usys_vmo_write(vmo_stack, 4096 * 16 - 16, &env, 8);
    usys_vmo_write(vmo_stack, 4096 * 16 - 24, &env, 8);

    usys_vmo_map_to_process(vmo_code, process, 0x20000000UL, PROT_WRITE | PROT_READ | PROT_EXEC, 0);
    usys_vmo_map_to_process(vmo_stack, process, 0x80000000UL - 4096 * 16, PROT_WRITE | PROT_READ, 0);

    slot_t thread = usys_thread_create(process, 0x80000000UL - 24, 0x20000000UL, NULL);

    return 0;
}