#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

#include <NK_Export.h>



#ifdef __UCLIBC__
extern long init_module(void *module, unsigned long len, const char *options);
extern long delete_module(const char *module, unsigned int flags);
#else
#include <sys/syscall.h>
#define init_module(mod, len, opts) syscall(__NR_init_module, mod, len, opts)
#define delete_module(mod, flags) syscall(__NR_delete_module, mod, flags)
#endif






static void systool_lsmod(char *drv_name)
{
    char cmd[60];
    snprintf(cmd, sizeof(cmd), "lsmod | grep %s", drv_name);

    NK_INFO("lsmod---------------");
    system(cmd);
    NK_INFO("--------------------");
}

static void* systool_try_to_mmap_file(const char *filename, size_t *file_max_sz)
{
    void *mem_mmap = MAP_FAILED;
    struct stat st;
    int fd;
    size_t image_size = 0;
    int ret;

    if (NULL == filename) {
        NK_ERROR("filename can't be NULL!");
        return NULL;
    }

    if (NULL == file_max_sz) {
        NK_ERROR("file_max_sz can't be NULL!");
        return NULL;
    }


    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        NK_ERROR("open failed! errno str: %s, ret: %d", strerror(errno), fd);
        goto FAIL_RETURN;
    }

    ret = fstat(fd, &st);
    if (0 != ret) {
        NK_ERROR("fstat failed! errno str: %s, ret: %d", strerror(errno), ret);
        goto FAIL_RETURN;
    }

    if (st.st_size <= 0 || st.st_size > *file_max_sz) {
        NK_ERROR("driver size is unexpected. size: %ld, allowed size: 1 ~ %zu", st.st_size, *file_max_sz);
        goto FAIL_RETURN;
    }

    image_size = (size_t)st.st_size;
    mem_mmap = mmap(NULL, image_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (MAP_FAILED == mem_mmap) {
        NK_ERROR("mmap failed! errno str: %s", strerror(errno));
        goto FAIL_RETURN;
    }

    if (htobe32(0x7f454C46) != *(uint32_t*)mem_mmap) {
        /* No ELF signature. Compressed module? */
        NK_ERROR("No ELF signature. Compressed module?");
        goto FAIL_RETURN;
    }

    /* Success. Report the size */
    *file_max_sz = image_size;

    close(fd);
    return mem_mmap;


FAIL_RETURN:

    if (MAP_FAILED != mem_mmap) {
        munmap(mem_mmap, image_size);
    }

    if (fd >= 0) {
        close(fd);
    }

    return NULL;
}


/*
static int systool_close_all_opened_fd(const int except_fds[]) {
    struct rlimit rl;
    int fd;

    DIR *d;

    pid_t cur_pid;
    char path[64];

    assert(except_fds);

    cur_pid = getpid();
    snprintf(path, sizeof(path), "/proc/%d/fd", cur_pid);
    NK_DEBUG("opening dir: %s", path);
    if ((d = opendir(path))) {
        NK_DEBUG(">>> Here!");

        struct dirent *de;

        while ((de = readdir(d))) {
            int found;
            long l;
            char *e = NULL;
            int i;

            NK_DEBUG(">>> Here!");

            if (de->d_name[0] == '.')
                continue;

            errno = 0;
            l = strtol(de->d_name, &e, 10);
            if (errno != 0 || !e || *e) {
                NK_ERROR("strtol failed: %s", strerror(errno));
                closedir(d);
                errno = EINVAL;
                return -1;
            }

            fd = (int) l;

            if ((long) fd != l) {
                NK_ERROR("(long) fd != l");
                closedir(d);
                errno = EINVAL;
                return -1;
            }

            if (fd < 3)
                continue;

            if (fd == dirfd(d))
                continue;

            found = 0;
            for (i = 0; except_fds[i] >= 0; i++)
                if (except_fds[i] == fd) {
                    found = 1;
                    break;
                }

            if (found)
                continue;

            if (close(fd) < 0) {
                int saved_errno;

                NK_ERROR("strtol failed: %s", strerror(errno));

                saved_errno = errno;
                closedir(d);
                errno = saved_errno;

                return -1;
            }
        }

        closedir(d);
        return 0;
    } else {
        NK_WARN("opendir failed: %s", strerror(errno));
        return -1;
    }


//    if (getrlimit(RLIMIT_NOFILE, &rl) < 0) {
//        NK_ERROR("getrlimit failed: %s", strerror(errno));
//        return -1;
//    }
//
//    for (fd = 0; fd < (int) rl.rlim_max; fd++) {
//        int i;
//
//        if (fd <= 3)
//            continue;
//
//        for (i = 0; except_fds[i] >= 0; i++)
//            if (except_fds[i] == fd)
//                continue;
//
//        if (close(fd) < 0 && errno != EBADF) {
//            NK_ERROR("close fd %d failed: ", fd, strerror(errno));
//            return -1;
//        }
//    }
//
//    return 0;
}
*/

static int closefrom(int fd)
{
    long max;
    int i;

#ifdef _SC_OPEN_MAX
    max = sysconf(_SC_OPEN_MAX);
#else
    max = getdtablesize();
#endif

    for (i = fd; i < max; i++) {
        if (close(i) == -1 && errno != EBADF) {
            return -1;
        }
    }

    return 0;
}

int APIS_SysTool_Load_Module(char *module_file_path)
{
    int fd;
    int ret = 0;
    long ret_long = 0;
    void *drv_file_mem = NULL;
    size_t file_sz_in_out = 0;

    if (NULL == module_file_path) {
        NK_ERROR("module_file_path can't be NULL!");
        return -1;
    }

    fd = open(module_file_path, O_RDONLY);
    if (fd < 0) {
        NK_ERROR("open() failed! errno str: %s, ret: %d", strerror(errno), fd);
        goto FAIL_RETURN;
    }

    file_sz_in_out = 2048 * 1024;
    drv_file_mem = systool_try_to_mmap_file(module_file_path, &file_sz_in_out);
    if (NULL == drv_file_mem) {

        char cmd[256];

        NK_WARN("mmap failed, execute insmod cmd instead");

        snprintf(cmd, sizeof(cmd), "insmod %s", module_file_path);
        NK_INFO("executing: %s", cmd);
        ret = system(cmd);
        if (0 != ret) {
            NK_ERROR("cmd error: %s", cmd);
        }

        ret = 0;

    } else {

        ret_long = init_module(drv_file_mem, file_sz_in_out, "");
        if (0 != ret_long) {
            NK_ERROR("init_module failed! ret: %ld, str errno: %s",
                     ret_long, strerror(errno));
            goto FAIL_RETURN;
        } else {
            ret = 0;
        }
    }


FUNC_RETURN:

    if (NULL != drv_file_mem) {
        munmap(drv_file_mem, file_sz_in_out);
    }

    if (fd >= 0) {
        close(fd);
    }

    return ret;


FAIL_RETURN:

    ret = -1;
    goto FUNC_RETURN;
}

int APIS_SysTool_Unload_Module(char *drv_name)
{
    int ret;
    long ret_long;
    if (NULL == drv_name) {
        NK_ERROR("drv_name can't be NULL!");
        return -1;
    }

    ret_long = delete_module(drv_name, 0);
    if (0 != ret_long) {
        char cmd[256];

//        NK_WARN("delete_module failed! ret: %ld, str errno: %s. try rmmod cmd",
//                ret_long, strerror(errno));

        snprintf(cmd, sizeof(cmd), "rmmod %s", drv_name);
        NK_INFO("executing: %s", cmd);
        ret = system(cmd);
        if (0 != ret) {
//            NK_ERROR("cmd error: %s", cmd);
            return -1;
        } else {
            return 0;
        }
    } else {
        return 0;
    }
}

pid_t APIS_SysTool_Find_Pid(char *program_name)
{
    DIR* dir;
    struct dirent* ent;
    char* endptr;
    char buf[512];

    dir = opendir("/proc");
    if (NULL == dir) {
        NK_ERROR("can't open /proc: %s", strerror(errno));
        return -1;
    }

    ent = readdir(dir);
    while(NULL != ent) {
        /* if endptr is not a null character, the directory is not
         * entirely numeric, so ignore it */
        long lpid = strtol(ent->d_name, &endptr, 10);
        if (*endptr != '\0') {
            continue;
        }

        /* try to open the cmdline file */
        snprintf(buf, sizeof(buf), "/proc/%ld/cmdline", lpid);
        FILE* fp = fopen(buf, "r");

        if (NULL != fp) {
            if (NULL != fgets(buf, sizeof(buf), fp)) {
                /* check the first token in the file, the program name */
                char *saveptr;
                char *first = strtok_r(buf, " ", &saveptr);
                if (!first || !program_name) {
                    fclose(fp);
                    closedir(dir);
                    return -1;
                }
                if (0 == strcmp(first, program_name)) {
                    fclose(fp);
                    closedir(dir);
                    return (pid_t)lpid;
                }
            }
            fclose(fp);
        }

        ent = readdir(dir);
    }

    closedir(dir);
    return -1;
}

// If you run script(which need run long time) at background, then you should
// not use system(), use this function (or other better function, if any) instead.
// eg. APIS_SysTool_Exec("program_name param1 param2 &");
int APIS_SysTool_Exec(const char *command)
{
    struct sigaction;
    pid_t childPid;
    int status;

    /* Is a shell available? */
    if (command == NULL) {
        NK_ERROR("command can't be NULL");
        return system(":") == 0;
    }

    NK_DEBUG("Executing Cmd: %s", command);


    switch (childPid = fork()) {
        case -1: /* fork() failed */
            status = -1;
            break;          /* Carry on to reset signal attributes */

        case 0: /* Child: exec command */
        {
//            int except[1] = { -1 };

            /* Close all fd inherited from parent expect std fds. */
//            if (0 != systool_close_all_opened_fd(except)) {
//                NK_ERROR("systool_close_all_opened_fd failed");
//            }

            if (0 != closefrom(3)) {
                NK_ERROR("closefrom failed");
            }

            execl("/bin/sh", "sh", "-c", command, (char *) NULL);
            _exit(127);                     /* We could not exec the shell */
        }

        default: /* Parent: wait for our child to terminate */

            while (waitpid(childPid, &status, 0) == -1) {
                if (errno != EINTR) {       /* Error other than EINTR */
                    status = -1;
                    break;                  /* So exit loop */
                }
            }
            break;
    }


    return status;
}