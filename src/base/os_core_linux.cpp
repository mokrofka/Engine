#include "base.h"

#if OS_LINUX

#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/inotify.h>
#include <sys/mman.h>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <linux/futex.h>
#include <time.h>
#include <unistd.h>

_MutexScope::_MutexScope(Mutex& mutex_) : mutex(mutex_) { os_mutex_lock(mutex); }
_MutexScope::~_MutexScope() { os_mutex_unlock(mutex); }

struct OS_LNX_FileIter {
	DIR* dir;
	struct dirent* dp;
	String path;
};
static_assert(sizeof(OS_LNX_FileIter) >= sizeof(OS_FileIter::memory));

struct OS_State {
	String binary_filepath;
	String binary_directory;
	String binary_name;
	u64 mem_commited;
	u64 mem_address_space_reserve;
	Array<String, 20> args;
	Array<String, 50> envs;
};

global_var OS_State os_st;

//////////////////////////////
//~ Syscall
#define SYS_read                    0
#define SYS_write                   1
#define SYS_open                    2
#define SYS_close                   3
#define SYS_stat                    4
#define SYS_fstat                   5
#define SYS_lstat                   6
#define SYS_poll                    7
#define SYS_lseek                   8
#define SYS_mmap                    9
#define SYS_mprotect                10
#define SYS_munmap                  11
#define SYS_brk                     12
#define SYS_rt_sigaction            13
#define SYS_rt_sigprocmask          14
#define SYS_rt_sigreturn            15
#define SYS_ioctl                   16
#define SYS_pread64                 17
#define SYS_pwrite64                18
#define SYS_readv                   19
#define SYS_writev                  20
#define SYS_access                  21
#define SYS_pipe                    22
#define SYS_select                  23
#define SYS_sched_yield             24
#define SYS_mremap                  25
#define SYS_msync                   26
#define SYS_mincore                 27
#define SYS_madvise                 28
#define SYS_shmget                  29
#define SYS_shmat                   30
#define SYS_shmctl                  31
#define SYS_dup                     32
#define SYS_dup2                    33
#define SYS_pause                   34
#define SYS_nanosleep               35
#define SYS_getitimer               36
#define SYS_alarm                   37
#define SYS_setitimer               38
#define SYS_getpid                  39
#define SYS_sendfile                40
#define SYS_socket                  41
#define SYS_connect                 42
#define SYS_accept                  43
#define SYS_sendto                  44
#define SYS_recvfrom                45
#define SYS_sendmsg                 46
#define SYS_recvmsg                 47
#define SYS_shutdown                48
#define SYS_bind                    49
#define SYS_listen                  50
#define SYS_getsockname             51
#define SYS_getpeername             52
#define SYS_socketpair              53
#define SYS_setsockopt              54
#define SYS_getsockopt              55
#define SYS_clone                   56
#define SYS_fork                    57
#define SYS_vfork                   58
#define SYS_execve                  59
#define SYS_exit                    60
#define SYS_wait4                   61
#define SYS_kill                    62
#define SYS_uname                   63
#define SYS_semget                  64
#define SYS_semop                   65
#define SYS_semctl                  66
#define SYS_shmdt                   67
#define SYS_msgget                  68
#define SYS_msgsnd                  69
#define SYS_msgrcv                  70
#define SYS_msgctl                  71
#define SYS_fcntl                   72
#define SYS_flock                   73
#define SYS_fsync                   74
#define SYS_fdatasync               75
#define SYS_truncate                76
#define SYS_ftruncate               77
#define SYS_getdents                78
#define SYS_getcwd                  79
#define SYS_chdir                   80
#define SYS_fchdir                  81
#define SYS_rename                  82
#define SYS_mkdir                   83
#define SYS_rmdir                   84
#define SYS_creat                   85
#define SYS_link                    86
#define SYS_unlink                  87
#define SYS_symlink                 88
#define SYS_readlink                89
#define SYS_chmod                   90
#define SYS_fchmod                  91
#define SYS_chown                   92
#define SYS_fchown                  93
#define SYS_lchown                  94
#define SYS_umask                   95
#define SYS_gettimeofday            96
#define SYS_getrlimit               97
#define SYS_getrusage               98
#define SYS_sysinfo                 99
#define SYS_times                   100
#define SYS_ptrace                  101
#define SYS_getuid                  102
#define SYS_syslog                  103
#define SYS_getgid                  104
#define SYS_setuid                  105
#define SYS_setgid                  106
#define SYS_geteuid                 107
#define SYS_getegid                 108
#define SYS_setpgid                 109
#define SYS_getppid                 110
#define SYS_getpgrp                 111
#define SYS_setsid                  112
#define SYS_setreuid                113
#define SYS_setregid                114
#define SYS_getgroups               115
#define SYS_setgroups               116
#define SYS_setresuid               117
#define SYS_getresuid               118
#define SYS_setresgid               119
#define SYS_getresgid               120
#define SYS_getpgid                 121
#define SYS_setfsuid                122
#define SYS_setfsgid                123
#define SYS_getsid                  124
#define SYS_capget                  125
#define SYS_capset                  126
#define SYS_rt_sigpending           127
#define SYS_rt_sigtimedwait         128
#define SYS_rt_sigqueueinfo         129
#define SYS_rt_sigsuspend           130
#define SYS_sigaltstack             131
#define SYS_utime                   132
#define SYS_mknod                   133
#define SYS_uselib                  134
#define SYS_personality             135
#define SYS_ustat                   136
#define SYS_statfs                  137
#define SYS_fstatfs                 138
#define SYS_sysfs                   139
#define SYS_getpriority             140
#define SYS_setpriority             141
#define SYS_sched_setparam          142
#define SYS_sched_getparam          143
#define SYS_sched_setscheduler      144
#define SYS_sched_getscheduler      145
#define SYS_sched_get_priority_max  146
#define SYS_sched_get_priority_min  147
#define SYS_sched_rr_get_interval   148
#define SYS_mlock                   149
#define SYS_munlock                 150
#define SYS_mlockall                151
#define SYS_munlockall              152
#define SYS_vhangup                 153
#define SYS_modify_ldt              154
#define SYS_pivot_root              155
#define SYS__sysctl                 156
#define SYS_prctl                   157
#define SYS_arch_prctl              158
#define SYS_adjtimex                159
#define SYS_setrlimit               160
#define SYS_chroot                  161
#define SYS_sync                    162
#define SYS_acct                    163
#define SYS_settimeofday            164
#define SYS_mount                   165
#define SYS_umount2                 166
#define SYS_swapon                  167
#define SYS_swapoff                 168
#define SYS_reboot                  169
#define SYS_sethostname             170
#define SYS_setdomainname           171
#define SYS_iopl                    172
#define SYS_ioperm                  173
#define SYS_create_module           174
#define SYS_init_module             175
#define SYS_delete_module           176
#define SYS_get_kernel_syms         177
#define SYS_query_module            178
#define SYS_quotactl                179
#define SYS_nfsservctl              180
#define SYS_getpmsg                 181
#define SYS_putpmsg                 182
#define SYS_afs_syscall             183
#define SYS_tuxcall                 184
#define SYS_security                185
#define SYS_gettid                  186
#define SYS_readahead               187
#define SYS_setxattr                188
#define SYS_lsetxattr               189
#define SYS_fsetxattr               190
#define SYS_getxattr                191
#define SYS_lgetxattr               192
#define SYS_fgetxattr               193
#define SYS_listxattr               194
#define SYS_llistxattr              195
#define SYS_flistxattr              196
#define SYS_removexattr             197
#define SYS_lremovexattr            198
#define SYS_fremovexattr            199
#define SYS_tkill                   200
#define SYS_time                    201
#define SYS_futex                   202
#define SYS_sched_setaffinity       203
#define SYS_sched_getaffinity       204
#define SYS_set_thread_area         205
#define SYS_io_setup                206
#define SYS_io_destroy              207
#define SYS_io_getevents            208
#define SYS_io_submit               209
#define SYS_io_cancel               210
#define SYS_get_thread_area         211
#define SYS_lookup_dcookie          212
#define SYS_epoll_create            213
#define SYS_epoll_ctl_old           214
#define SYS_epoll_wait_old          215
#define SYS_remap_file_pages        216
#define SYS_getdents64              217
#define SYS_set_tid_address         218
#define SYS_restart_syscall         219
#define SYS_semtimedop              220
#define SYS_fadvise64               221
#define SYS_timer_create            222
#define SYS_timer_settime           223
#define SYS_timer_gettime           224
#define SYS_timer_getoverrun        225
#define SYS_timer_delete            226
#define SYS_clock_settime           227
#define SYS_clock_gettime           228
#define SYS_clock_getres            229
#define SYS_clock_nanosleep         230
#define SYS_exit_group              231
#define SYS_epoll_wait              232
#define SYS_epoll_ctl               233
#define SYS_tgkill                  234
#define SYS_utimes                  235
#define SYS_vserver                 236
#define SYS_mbind                   237
#define SYS_set_mempolicy           238
#define SYS_get_mempolicy           239
#define SYS_mq_open                 240
#define SYS_mq_unlink               241
#define SYS_mq_timedsend            242
#define SYS_mq_timedreceive         243
#define SYS_mq_notify               244
#define SYS_mq_getsetattr           245
#define SYS_kexec_load              246
#define SYS_waitid                  247
#define SYS_add_key                 248
#define SYS_request_key             249
#define SYS_keyctl                  250
#define SYS_ioprio_set              251
#define SYS_ioprio_get              252
#define SYS_inotify_init            253
#define SYS_inotify_add_watch       254
#define SYS_inotify_rm_watch        255
#define SYS_migrate_pages           256
#define SYS_openat                  257
#define SYS_mkdirat                 258
#define SYS_mknodat                 259
#define SYS_fchownat                260
#define SYS_futimesat               261
#define SYS_newfstatat              262
#define SYS_unlinkat                263
#define SYS_renameat                264
#define SYS_linkat                  265
#define SYS_symlinkat               266
#define SYS_readlinkat              267
#define SYS_fchmodat                268
#define SYS_faccessat               269
#define SYS_pselect6                270
#define SYS_ppoll                   271
#define SYS_unshare                 272
#define SYS_set_robust_list         273
#define SYS_get_robust_list         274
#define SYS_splice                  275
#define SYS_tee                     276
#define SYS_sync_file_range         277
#define SYS_vmsplice                278
#define SYS_move_pages              279
#define SYS_utimensat               280
#define SYS_epoll_pwait             281
#define SYS_signalfd                282
#define SYS_timerfd_create          283
#define SYS_eventfd                 284
#define SYS_fallocate               285
#define SYS_timerfd_settime         286
#define SYS_timerfd_gettime         287
#define SYS_accept4                 288
#define SYS_signalfd4               289
#define SYS_eventfd2                290
#define SYS_epoll_create1           291
#define SYS_dup3                    292
#define SYS_pipe2                   293
#define SYS_inotify_init1           294
#define SYS_preadv                  295
#define SYS_pwritev                 296
#define SYS_rt_tgsigqueueinfo       297
#define SYS_perf_event_open         298
#define SYS_recvmmsg                299
#define SYS_fanotify_init           300
#define SYS_fanotify_mark           301
#define SYS_prlimit64               302
#define SYS_name_to_handle_at       303
#define SYS_open_by_handle_at       304
#define SYS_clock_adjtime           305
#define SYS_syncfs                  306
#define SYS_sendmmsg                307
#define SYS_setns                   308
#define SYS_getcpu                  309
#define SYS_process_vm_readv        310
#define SYS_process_vm_writev       311
#define SYS_kcmp                    312
#define SYS_finit_module            313
#define SYS_sched_setattr           314
#define SYS_sched_getattr           315
#define SYS_renameat2               316
#define SYS_seccomp                 317
#define SYS_getrandom               318
#define SYS_memfd_create            319
#define SYS_kexec_file_load         320
#define SYS_bpf                     321
#define SYS_execveat                322
#define SYS_userfaultfd             323
#define SYS_membarrier              324
#define SYS_mlock2                  325
#define SYS_copy_file_range         326
#define SYS_preadv2                 327
#define SYS_pwritev2                328
#define SYS_pkey_mprotect           329
#define SYS_pkey_alloc              330
#define SYS_pkey_free               331
#define SYS_statx                   332
#define SYS_io_pgetevents           333
#define SYS_rseq                    334
#define SYS_pidfd_send_signal       424
#define SYS_io_uring_setup          425
#define SYS_io_uring_enter          426
#define SYS_io_uring_register       427
#define SYS_open_tree               428
#define SYS_move_mount              429
#define SYS_fsopen                  430
#define SYS_fsconfig                431
#define SYS_fsmount                 432
#define SYS_fspick                  433
#define SYS_pidfd_open              434
#define SYS_clone3                  435
#define SYS_close_range             436
#define SYS_openat2                 437
#define SYS_pidfd_getfd             438
#define SYS_faccessat2              439
#define SYS_process_madvise         440
#define SYS_epoll_pwait2            441
#define SYS_mount_setattr           442
#define SYS_quotactl_fd             443
#define SYS_landlock_create_ruleset 444
#define SYS_landlock_add_rule       445
#define SYS_landlock_restrict_self  446
#define SYS_memfd_secret            447
#define SYS_process_mrelease        448
#define SYS_futex_waitv             449
#define SYS_set_mempolicy_home_node 450
#define SYS_cachestat               451
#define SYS_fchmodat2               452
#define SYS_map_shadow_stack        453

enum OS_LNX_Error {
	OS_LNX_Error_None            = 0,
	// Error-base
	OS_LNX_Error_EPERM           = 1,
	OS_LNX_Error_ENOENT          = 2,
	OS_LNX_Error_ESRCH           = 3,
	OS_LNX_Error_EINTR           = 4,
	OS_LNX_Error_EIO             = 5,
	OS_LNX_Error_ENXIO           = 6,
	OS_LNX_Error_E2BIG           = 7,
	OS_LNX_Error_ENOEXEC         = 8,
	OS_LNX_Error_EBADF           = 9,
	OS_LNX_Error_ECHILD          = 10,
	OS_LNX_Error_EAGAIN          = 11,
	OS_LNX_Error_ENOMEM          = 12,
	OS_LNX_Error_EACCES          = 13,
	OS_LNX_Error_EFAULT          = 14,
	OS_LNX_Error_ENOTBLK         = 15,
	OS_LNX_Error_EBUSY           = 16,
	OS_LNX_Error_EEXIST          = 17,
	OS_LNX_Error_EXDEV           = 18,
	OS_LNX_Error_ENODEV          = 19,
	OS_LNX_Error_ENOTDIR         = 20,
	OS_LNX_Error_EISDIR          = 21,
	OS_LNX_Error_EINVAL          = 22,
	OS_LNX_Error_ENFILE          = 23,
	OS_LNX_Error_EMFILE          = 24,
	OS_LNX_Error_ENOTTY          = 25,
	OS_LNX_Error_ETXTBSY         = 26,
	OS_LNX_Error_EFBIG           = 27,
	OS_LNX_Error_ENOSPC          = 28,
	OS_LNX_Error_ESPIPE          = 29,
	OS_LNX_Error_EROFS           = 30,
	OS_LNX_Error_EMLINK          = 31,
	OS_LNX_Error_EPIPE           = 32,
	OS_LNX_Error_EDOM            = 33,
	OS_LNX_Error_ERANGE          = 34,
	// Linux
	OS_LNX_Error_EDEADLK         = 35,
	OS_LNX_Error_ENAMETOOLONG    = 36,
	OS_LNX_Error_ENOLCK          = 37,
	OS_LNX_Error_ENOSYS          = 38,
	OS_LNX_Error_ENOTEMPTY       = 39,
	OS_LNX_Error_ELOOP           = 40,
	OS_LNX_Error_EUNKNOWN_41     = 41,
	OS_LNX_Error_ENOMSG          = 42,
	OS_LNX_Error_EIDRM           = 43,
	OS_LNX_Error_ECHRNG          = 44,
	OS_LNX_Error_EL2NSYNC        = 45,
	OS_LNX_Error_EL3HLT          = 46,
	OS_LNX_Error_EL3RST          = 47,
	OS_LNX_Error_ELNRNG          = 48,
	OS_LNX_Error_EUNATCH         = 49,
	OS_LNX_Error_ENOCSI          = 50,
	OS_LNX_Error_EL2HLT          = 51,
	OS_LNX_Error_EBADE           = 52,
	OS_LNX_Error_EBADR           = 53,
	OS_LNX_Error_EXFULL          = 54,
	OS_LNX_Error_ENOANO          = 55,
	OS_LNX_Error_EBADRQC         = 56,
	OS_LNX_Error_EBADSLT         = 57,
	OS_LNX_Error_EUNKNOWN_58     = 58,
	OS_LNX_Error_EBFONT          = 59,
	OS_LNX_Error_ENOSTR          = 60,
	OS_LNX_Error_ENODATA         = 61,
	OS_LNX_Error_ETIME           = 62,
	OS_LNX_Error_ENOSR           = 63,
	OS_LNX_Error_ENONET          = 64,
	OS_LNX_Error_ENOPKG          = 65,
	OS_LNX_Error_EREMOTE         = 66,
	OS_LNX_Error_ENOLINK         = 67,
	OS_LNX_Error_EADV            = 68,
	OS_LNX_Error_ESRMNT          = 69,
	OS_LNX_Error_ECOMM           = 70,
	OS_LNX_Error_EPROTO          = 71,
	OS_LNX_Error_EMULTIHOP       = 72,
	OS_LNX_Error_EDOTDOT         = 73,
	OS_LNX_Error_EBADMSG         = 74,
	OS_LNX_Error_EOVERFLOW       = 75,
	OS_LNX_Error_ENOTUNIQ        = 76,
	OS_LNX_Error_EBADFD          = 77,
	OS_LNX_Error_EREMCHG         = 78,
	OS_LNX_Error_ELIBACC         = 79,
	OS_LNX_Error_ELIBBAD         = 80,
	OS_LNX_Error_ELIBSCN         = 81,
	OS_LNX_Error_ELIBMAX         = 82,
	OS_LNX_Error_ELIBEXEC        = 83,
	OS_LNX_Error_EILSEQ          = 84,
	OS_LNX_Error_ERESTART        = 85,
	OS_LNX_Error_ESTRPIPE        = 86,
	OS_LNX_Error_EUSERS          = 87,
	OS_LNX_Error_ENOTSOCK        = 88,
	OS_LNX_Error_EDESTADDRREQ    = 89,
	OS_LNX_Error_EMSGSIZE        = 90,
	OS_LNX_Error_EPROTOTYPE      = 91,
	OS_LNX_Error_ENOPROTOOPT     = 92,
	OS_LNX_Error_EPROTONOSUPPORT = 93,
	OS_LNX_Error_ESOCKTNOSUPPORT = 94,
	OS_LNX_Error_EOPNOTSUPP      = 95,
	OS_LNX_Error_EPFNOSUPPORT    = 96,
	OS_LNX_Error_EAFNOSUPPORT    = 97,
	OS_LNX_Error_EADDRINUSE      = 98,
	OS_LNX_Error_EADDRNOTAVAIL   = 99,
	OS_LNX_Error_ENETDOWN        = 100,
	OS_LNX_Error_ENETUNREACH     = 101,
	OS_LNX_Error_ENETRESET       = 102,
	OS_LNX_Error_ECONNABORTED    = 103,
	OS_LNX_Error_ECONNRESET      = 104,
	OS_LNX_Error_ENOBUFS         = 105,
	OS_LNX_Error_EISCONN         = 106,
	OS_LNX_Error_ENOTCONN        = 107,
	OS_LNX_Error_ESHUTDOWN       = 108,
	OS_LNX_Error_ETOOMANYREFS    = 109,
	OS_LNX_Error_ETIMEDOUT       = 110,
	OS_LNX_Error_ECONNREFUSED    = 111,
	OS_LNX_Error_EHOSTDOWN       = 112,
	OS_LNX_Error_EHOSTUNREACH    = 113,
	OS_LNX_Error_EALREADY        = 114,
	OS_LNX_Error_EINPROGRESS     = 115,
	OS_LNX_Error_ESTALE          = 116,
	OS_LNX_Error_EUCLEAN         = 117,
	OS_LNX_Error_ENOTNAM         = 118,
	OS_LNX_Error_ENAVAIL         = 119,
	OS_LNX_Error_EISNAM          = 120,
	OS_LNX_Error_EREMOTEIO       = 121,
	OS_LNX_Error_EDQUOT          = 122,
	OS_LNX_Error_ENOMEDIUM       = 123,
	OS_LNX_Error_EMEDIUMTYPE     = 124,
	OS_LNX_Error_ECANCELED       = 125,
	OS_LNX_Error_ENOKEY          = 126,
	OS_LNX_Error_EKEYEXPIRED     = 127,
	OS_LNX_Error_EKEYREVOKED     = 128,
	OS_LNX_Error_EKEYREJECTED    = 129,
	OS_LNX_Error_EOWNERDEAD      = 130,
	OS_LNX_Error_ENOTRECOVERABLE = 131,
	OS_LNX_Error_ERFKILL         = 132,
	OS_LNX_Error_EHWPOISON       = 133,
	OS_LNX_Error_COUNT,
};

const read_only String lnx_error_strs[] = {
	[OS_LNX_Error_EPERM]           = "Operation not permitted",
	[OS_LNX_Error_ENOENT]          = "No such file or directory",
	[OS_LNX_Error_ESRCH]           = "No such process",
	[OS_LNX_Error_EINTR]           = "Interrupted system call",
	[OS_LNX_Error_EIO]             = "Input/output error",
	[OS_LNX_Error_ENXIO]           = "No such device or address",
	[OS_LNX_Error_E2BIG]           = "Argument list too long",
	[OS_LNX_Error_ENOEXEC]         = "Exec format error",
	[OS_LNX_Error_EBADF]           = "Bad file descriptor",
	[OS_LNX_Error_ECHILD]          = "No child processes",
	[OS_LNX_Error_EAGAIN]          = "Resource temporarily unavailable",
	[OS_LNX_Error_ENOMEM]          = "Cannot allocate memory",
	[OS_LNX_Error_EACCES]          = "Permission denied",
	[OS_LNX_Error_EFAULT]          = "Bad address",
	[OS_LNX_Error_ENOTBLK]         = "Block device required",
	[OS_LNX_Error_EBUSY]           = "Device or resource busy",
	[OS_LNX_Error_EEXIST]          = "File exists",
	[OS_LNX_Error_EXDEV]           = "Invalid cross-device link",
	[OS_LNX_Error_ENODEV]          = "No such device",
	[OS_LNX_Error_ENOTDIR]         = "Not a directory",
	[OS_LNX_Error_EISDIR]          = "Is a directory",
	[OS_LNX_Error_EINVAL]          = "Invalid argument",
	[OS_LNX_Error_ENFILE]          = "Too many open files in system",
	[OS_LNX_Error_EMFILE]          = "Too many open files",
	[OS_LNX_Error_ENOTTY]          = "Inappropriate ioctl for device",
	[OS_LNX_Error_ETXTBSY]         = "Text file busy",
	[OS_LNX_Error_EFBIG]           = "File too large",
	[OS_LNX_Error_ENOSPC]          = "No space left on device",
	[OS_LNX_Error_ESPIPE]          = "Illegal seek",
	[OS_LNX_Error_EROFS]           = "Read-only file system",
	[OS_LNX_Error_EMLINK]          = "Too many links",
	[OS_LNX_Error_EPIPE]           = "Broken pipe",
	[OS_LNX_Error_EDOM]            = "Numerical argument out of domain",
	[OS_LNX_Error_ERANGE]          = "Numerical result out of range",
	[OS_LNX_Error_EDEADLK]         = "Resource deadlock avoided",
	[OS_LNX_Error_ENAMETOOLONG]    = "File name too long",
	[OS_LNX_Error_ENOLCK]          = "No locks available",
	[OS_LNX_Error_ENOSYS]          = "Function not implemented",
	[OS_LNX_Error_ENOTEMPTY]       = "Directory not empty",
	[OS_LNX_Error_ELOOP]           = "Too many levels of symbolic links",
	[OS_LNX_Error_EUNKNOWN_41]     = "Unknown Error (41)",
	[OS_LNX_Error_ENOMSG]          = "No message of desired type",
	[OS_LNX_Error_EIDRM]           = "Identifier removed",
	[OS_LNX_Error_ECHRNG]          = "Channel number out of range",
	[OS_LNX_Error_EL2NSYNC]        = "Level 2 not synchronized",
	[OS_LNX_Error_EL3HLT]          = "Level 3 halted",
	[OS_LNX_Error_EL3RST]          = "Level 3 reset",
	[OS_LNX_Error_ELNRNG]          = "Link number out of range",
	[OS_LNX_Error_EUNATCH]         = "Protocol driver not attached",
	[OS_LNX_Error_ENOCSI]          = "No CSI structure available",
	[OS_LNX_Error_EL2HLT]          = "Level 2 halted",
	[OS_LNX_Error_EBADE]           = "Invalid exchange",
	[OS_LNX_Error_EBADR]           = "Invalid request descriptor",
	[OS_LNX_Error_EXFULL]          = "Exchange full",
	[OS_LNX_Error_ENOANO]          = "No anode",
	[OS_LNX_Error_EBADRQC]         = "Invalid request code",
	[OS_LNX_Error_EBADSLT]         = "Invalid slot",
	[OS_LNX_Error_EUNKNOWN_58]     = "Unknown Error (58)",
	[OS_LNX_Error_EBFONT]          = "Bad font file format",
	[OS_LNX_Error_ENOSTR]          = "Device not a stream",
	[OS_LNX_Error_ENODATA]         = "No data available",
	[OS_LNX_Error_ETIME]           = "Timer expired",
	[OS_LNX_Error_ENOSR]           = "Out of streams resources",
	[OS_LNX_Error_ENONET]          = "Machine is not on the network",
	[OS_LNX_Error_ENOPKG]          = "Package not installed",
	[OS_LNX_Error_EREMOTE]         = "Object is remote",
	[OS_LNX_Error_ENOLINK]         = "Link has been severed",
	[OS_LNX_Error_EADV]            = "Advertise error",
	[OS_LNX_Error_ESRMNT]          = "Srmount error",
	[OS_LNX_Error_ECOMM]           = "Communication error on send",
	[OS_LNX_Error_EPROTO]          = "Protocol error",
	[OS_LNX_Error_EMULTIHOP]       = "Multihop attempted",
	[OS_LNX_Error_EDOTDOT]         = "RFS specific error",
	[OS_LNX_Error_EBADMSG]         = "Bad message",
	[OS_LNX_Error_EOVERFLOW]       = "Value too large for defined data type",
	[OS_LNX_Error_ENOTUNIQ]        = "Name not unique on network",
	[OS_LNX_Error_EBADFD]          = "File descriptor in bad state",
	[OS_LNX_Error_EREMCHG]         = "Remote address changed",
	[OS_LNX_Error_ELIBACC]         = "Can not access a needed shared library",
	[OS_LNX_Error_ELIBBAD]         = "Accessing a corrupted shared library",
	[OS_LNX_Error_ELIBSCN]         = ".lib section in a.out corrupted",
	[OS_LNX_Error_ELIBMAX]         = "Attempting to link in too many shared libraries",
	[OS_LNX_Error_ELIBEXEC]        = "Cannot exec a shared library directly",
	[OS_LNX_Error_EILSEQ]          = "Invalid or incomplete multibyte or wide character",
	[OS_LNX_Error_ERESTART]        = "Interrupted system call should be restarted",
	[OS_LNX_Error_ESTRPIPE]        = "Streams pipe error",
	[OS_LNX_Error_EUSERS]          = "Too many users",
	[OS_LNX_Error_ENOTSOCK]        = "Socket operation on non-socket",
	[OS_LNX_Error_EDESTADDRREQ]    = "Destination address required",
	[OS_LNX_Error_EMSGSIZE]        = "Message too long",
	[OS_LNX_Error_EPROTOTYPE]      = "Protocol wrong type for socket",
	[OS_LNX_Error_ENOPROTOOPT]     = "Protocol not available",
	[OS_LNX_Error_EPROTONOSUPPORT] = "Protocol not supported",
	[OS_LNX_Error_ESOCKTNOSUPPORT] = "Socket type not supported",
	[OS_LNX_Error_EOPNOTSUPP]      = "Operation not supported",
	[OS_LNX_Error_EPFNOSUPPORT]    = "Protocol family not supported",
	[OS_LNX_Error_EAFNOSUPPORT]    = "Address family not supported by protocol",
	[OS_LNX_Error_EADDRINUSE]      = "Address already in use",
	[OS_LNX_Error_EADDRNOTAVAIL]   = "Cannot assign requested address",
	[OS_LNX_Error_ENETDOWN]        = "Network is down",
	[OS_LNX_Error_ENETUNREACH]     = "Network is unreachable",
	[OS_LNX_Error_ENETRESET]       = "Network dropped connection on reset",
	[OS_LNX_Error_ECONNABORTED]    = "Software caused connection abort",
	[OS_LNX_Error_ECONNRESET]      = "Connection reset by peer",
	[OS_LNX_Error_ENOBUFS]         = "No buffer space available",
	[OS_LNX_Error_EISCONN]         = "Transport endpoint is already connected",
	[OS_LNX_Error_ENOTCONN]        = "Transport endpoint is not connected",
	[OS_LNX_Error_ESHUTDOWN]       = "Cannot send after transport endpoint shutdown",
	[OS_LNX_Error_ETOOMANYREFS]    = "Too many references: cannot splice",
	[OS_LNX_Error_ETIMEDOUT]       = "Connection timed out",
	[OS_LNX_Error_ECONNREFUSED]    = "Connection refused",
	[OS_LNX_Error_EHOSTDOWN]       = "Host is down",
	[OS_LNX_Error_EHOSTUNREACH]    = "No route to host",
	[OS_LNX_Error_EALREADY]        = "Operation already in progress",
	[OS_LNX_Error_EINPROGRESS]     = "Operation now in progress",
	[OS_LNX_Error_ESTALE]          = "Stale file handle",
	[OS_LNX_Error_EUCLEAN]         = "Structure needs cleaning",
	[OS_LNX_Error_ENOTNAM]         = "Not a XENIX named type file",
	[OS_LNX_Error_ENAVAIL]         = "No XENIX semaphores available",
	[OS_LNX_Error_EISNAM]          = "Is a named type file",
	[OS_LNX_Error_EREMOTEIO]       = "Remote I/O error",
	[OS_LNX_Error_EDQUOT]          = "Disk quota exceeded",
	[OS_LNX_Error_ENOMEDIUM]       = "No medium found",
	[OS_LNX_Error_EMEDIUMTYPE]     = "Wrong medium type",
	[OS_LNX_Error_ECANCELED]       = "Operation canceled",
	[OS_LNX_Error_ENOKEY]          = "Required key not available",
	[OS_LNX_Error_EKEYEXPIRED]     = "Key has expired",
	[OS_LNX_Error_EKEYREVOKED]     = "Key has been revoked",
	[OS_LNX_Error_EKEYREJECTED]    = "Key was rejected by service",
	[OS_LNX_Error_EOWNERDEAD]      = "Owner died",
	[OS_LNX_Error_ENOTRECOVERABLE] = "State not recoverable",
	[OS_LNX_Error_ERFKILL]         = "Operation not possible due to RF-kill",
	[OS_LNX_Error_EHWPOISON]       = "Memory page has hardware error",
};

enum OS_LNX_ClockId {
	OS_LNX_ClockId_REALTIME           = 0,
	OS_LNX_ClockId_MONOTONIC          = 1,
	OS_LNX_ClockId_PROCESS_CPUTIME_ID = 2,
	OS_LNX_ClockId_THREAD_CPUTIME_ID  = 3,
	OS_LNX_ClockId_MONOTONIC_RAW      = 4,
	OS_LNX_ClockId_REALTIME_COARSE    = 5,
	OS_LNX_ClockId_MONOTONIC_COARSE   = 6,
	OS_LNX_ClockId_BOOTTIME           = 7,
	OS_LNX_ClockId_REALTIME_ALARM     = 8,
	OS_LNX_ClockId_BOOTTIME_ALARM     = 9,
};

struct OS_LNX_TimeSpec {
	u64 time_sec;
	u64 time_nsec;
};

typedef u32	OS_LNX_OpenFlags;
enum {
 OS_LNX_OpenFlag_RDONLY = 0,
 OS_LNX_OpenFlag_WRONLY = 1<<0,
 OS_LNX_OpenFlag_RDWR   = 1<<1,
 OS_LNX_OpenFlag_CREAT  = 1<<6,
 OS_LNX_OpenFlag_TRUNC  = 1<<9,
 OS_LNX_OpenFlag_APPEND = 1<<10,
	OS_LNX_OpenFlag_CLOEXEC = 1<<19,
};

#define OS_LNX_STDIN_FILENO OS_LNX_Fd(0)
#define OS_LNX_STDOUT_FILENO OS_LNX_Fd(1)
#define OS_LNX_STDERR_FILENO OS_LNX_Fd(2)
#define OS_LNX_AT_FDCWD OS_LNX_Fd(-100)

typedef u32 OS_LNX_MemProtectinFlags;
enum {
	OS_LNX_MemProtectionFlag_None  = 0,
	OS_LNX_MemProtectionFlag_READ  = 1<<0,
	OS_LNX_MemProtectionFlag_WRITE = 1<<1,
	OS_LNX_MemProtectionFlag_EXEC  = 1<<2,
};

typedef u32 OS_LNX_MapFlags;
enum {
	OS_LNX_MapFlag_PRIVATE = 1<<1,
	OS_LNX_MapFlag_ANONYMOUS = 1<<5,
};

typedef i32 OS_LNX_Fd;

struct OS_LNX_Stat {
	u64 dev;
	u64 ino;
	u64 nlink;
	u32 mode;
	u32 uid;
	u32 gid;
	u32 _0;
	u64 rdev;
	u64 size;
	u64 blksize;
	u64 blocks;
	OS_LNX_TimeSpec atime;
	OS_LNX_TimeSpec mtime;
	OS_LNX_TimeSpec ctime;
	u64 _1[3];
};

i64 os_syscall0(u64 n) {
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n)
		: "rcx", "r11", "memory");
	return res;
}
i64 os_syscall1(u64 n, u64 a) {
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n), "D"(a)
		: "rcx", "r11", "memory");
	return res;
}
i64 os_syscall2(u64 n, u64 a, u64 b) {
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n), "D"(a), "S"(b)
		: "rcx", "r11", "memory");
	return res;
}
i64 os_syscall3(u64 n, u64 a, u64 b, u64 c) {
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n), "D"(a), "S"(b), "d"(c)
		: "rcx", "r11", "memory");
	return res;
}
i64 os_syscall4(u64 n, u64 a, u64 b, u64 c, u64 d) {
	register i64 r10 __asm__("r10") = d;
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10)
		: "rcx", "r11", "memory");
	return res;
}
i64 os_syscall5(u64 n, u64 a, u64 b, u64 c, u64 d, u64 e) {
	register i64 r10 __asm__("r10") = d;
	register i64 r8 __asm__("r8") = e;
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8)
		: "rcx", "r11", "memory");
	return res;
}
i64 os_syscall6(u64 n, u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) {
	register i64 r10 __asm__("r10") = d;
	register i64 r8 __asm__("r8") = e;
	register i64 r9 __asm__("r9") = f;
	i64 res;
	__asm__ volatile("syscall" : "=a"(res)
		: "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
		: "rcx", "r11", "memory");
	return res;
}

#define os_sys0(n)             os_syscall0(n)
#define os_sys1(n,a)           os_syscall1(n,u64(a))
#define os_sys2(n,a,b)         os_syscall2(n,u64(a),u64(b))
#define os_sys3(n,a,b,c)       os_syscall3(n,u64(a),u64(b),u64(c))
#define os_sys4(n,a,b,c,d)     os_syscall4(n,u64(a),u64(b),u64(c),u64(d))
#define os_sys5(n,a,b,c,d,e)   os_syscall5(n,u64(a),u64(b),u64(c),u64(d),u64(e))
#define os_sys6(n,a,b,c,d,e,f) os_syscall6(n,u64(a),u64(b),u64(c),u64(d),u64(e),u64(f))
 
#define OS_PICK(_0,_1,_2,_3,_4,_5,_6,name,...) name
#define os_syscall(...) OS_PICK(__VA_ARGS__, os_sys6, os_sys5, os_sys4, os_sys3, os_sys2, os_sys1, os_sys0)(__VA_ARGS__)

OS_LNX_Error os_lnx_error_unwrap(i64 ret, i64* out) {
	if(ret < 0) {
		return OS_LNX_Error(-ret);
	} else {
		*out = ret;
		return OS_LNX_Error_None;
	}
}

OS_LNX_Error os_lnx_read(OS_LNX_Fd fd, Bytes out_bytes, i64* out) {
	i64 ret = os_syscall(SYS_read, fd, out_bytes.data, out_bytes.count);
	return os_lnx_error_unwrap(ret, (i64*)out);
}

OS_LNX_Error os_lnx_write(OS_LNX_Fd fd, Bytes bytes, i64* out) {
	i64 ret = os_syscall(SYS_write, fd, bytes.data, bytes.count);
	return os_lnx_error_unwrap(ret, (i64*)out);
}

OS_LNX_Error os_lnx_open(OS_LNX_Fd* fd, u8* path, OS_LNX_OpenFlags flags, OS_PermissionFlags perm) {
	i64 ret = os_syscall(SYS_open, path, flags, perm);
	return os_lnx_error_unwrap(ret, (i64*)fd);
}

OS_LNX_Error os_lnx_close(OS_LNX_Fd fd) {
	i64 ret = os_syscall(SYS_close, fd);
	return OS_LNX_Error(-ret);
}

OS_LNX_Error os_lnx_clock_gettime(OS_LNX_ClockId clock, OS_LNX_TimeSpec* ts) {
	i64 ret = os_syscall(SYS_clock_gettime, clock, ts);
	return OS_LNX_Error(-ret);
}

void os_lnx_exit(i32 code) {
	os_syscall(SYS_exit, code);
	unreachable;
}

void os_lnx_exit_group(i32 code) {
	os_syscall(SYS_exit_group, code);
	unreachable;
}

OS_LNX_Error os_lnx_nanosleep(OS_LNX_TimeSpec* ts) {
	i64 ret = os_syscall(SYS_clock_nanosleep, OS_LNX_ClockId_MONOTONIC, 0, ts, nil);
	return OS_LNX_Error(-ret);
}

OS_LNX_Error os_lnx_writev(OS_LNX_Fd fd, Slice<Bytes> iov, i64* out) {
	i64 ret = os_syscall(SYS_writev, fd, iov.data, iov.count);
	return os_lnx_error_unwrap(ret, out);
}

OS_LNX_Error os_lnx_mmap(void* out, u64 addr, u64 size, OS_LNX_MemProtectinFlags prot, OS_LNX_MapFlags flags, OS_LNX_Fd fd = -1, u64 offset = 0) {
	i64 ret = os_syscall(SYS_mmap, addr, size, prot, flags, fd, offset);
	return os_lnx_error_unwrap(ret, (i64*)out);
}

OS_LNX_Error os_lnx_mprotect(u64 adds, u64 size, OS_LNX_MemProtectinFlags prot) {
	i64 ret = os_syscall(SYS_mprotect, adds, size, prot);
	return OS_LNX_Error(-ret);
}

OS_LNX_Error os_lnx_munmap(u64 adds, u64 size) {
	i64 ret = os_syscall(SYS_munmap, adds, size);
	return OS_LNX_Error(-ret);
}

OS_LNX_Error os_lnx_stat(u8* path, OS_LNX_Stat* stat) {
	i64 ret = os_syscall(SYS_stat, path, stat);
	return OS_LNX_Error(-ret);
}

OS_LNX_Error os_lnx_fstat(OS_LNX_Fd fd, u8* path, OS_LNX_Stat* stat) {
	i64 ret = os_syscall(SYS_fstat, fd, stat);
	return OS_LNX_Error(-ret);
}

// time[0] is access time, time[1] is modification time
OS_LNX_Error os_lnx_utimensat(OS_LNX_Fd fd, u8* path, OS_LNX_TimeSpec* time) {
	i64 ret = os_syscall(SYS_utimensat, fd, path, time, 0);
	return OS_LNX_Error(-ret);
}

//////////////////////////////
// OS api
String os_lnx_error_str(OS_LNX_Error err) {
	if(InRange(err, 0, OS_LNX_Error_COUNT)) {
		return lnx_error_strs[err];
	}
	return "Unknown Error";
}

OS_Error os_lnx_platform_error(OS_LNX_Error err) {
	switch(err) {
		default: return OS_Error(err);
		case OS_LNX_Error_None: return OS_Error_None;
		case OS_LNX_Error_EPERM:
		case OS_LNX_Error_EACCES:
		 return OS_Error_PermissionDenied;
		case OS_LNX_Error_EEXIST: return OS_Error_Exist;
		case OS_LNX_Error_ENOENT: return OS_Error_NotExist;
	}
}

String os_error_str(OS_Error err) {
	switch(err) {
		case OS_Error_None:             return "";
		case OS_Error_PermissionDenied: return "permission denied";
		case OS_Error_Exist:            return "file already exists";
		case OS_Error_NotExist:         return "file does not exist";
	}
	return os_lnx_error_str(OS_LNX_Error(err));
}

OS_Error os_open(OS_Fd* out, String path, OS_FileFlags flags, OS_PermissionFlags perm) {
	OS_LNX_OpenFlags lnx_flags = OS_LNX_OpenFlag_CLOEXEC;
	u8* cpath = str_copy_alloca(path);
	if(flags & OS_FileFlag_Read && flags & OS_FileFlag_Write) {
		lnx_flags = OS_LNX_OpenFlag_RDWR;
	} else if(flags & OS_FileFlag_Write) {
		lnx_flags = OS_LNX_OpenFlag_WRONLY;
	}
	if(flags & OS_FileFlag_Trunc) {
		lnx_flags |= OS_LNX_OpenFlag_TRUNC;
	}
	if(flags & OS_FileFlag_Append) {
		lnx_flags |= OS_LNX_OpenFlag_APPEND;
	}
	if(flags & (OS_FileFlag_Write|OS_FileFlag_Append)) {
		lnx_flags |= OS_LNX_OpenFlag_CREAT;
	}
	OS_LNX_Fd fd = 0;
	var err = os_lnx_open(&fd, cpath, lnx_flags, perm);
	if(err != OS_LNX_Error_None) {
		return os_lnx_platform_error(err);
	}
	out->v = fd;
	return OS_Error_None;
}

OS_Error os_close(OS_Fd fd) {
	if(fd.v == 0) return {};
	var err = os_lnx_close(fd.v);
	return os_lnx_platform_error(err);
}

String os_cur_filepath()     { return os_st.binary_filepath; }
String os_cur_directory()    { return str_path_dir(os_st.binary_filepath); }
String os_cur_binary_name()  { return str_path_file(os_st.binary_filepath); }
u64 os_commited_size()       { return os_st.mem_commited; }
u64 os_reserved_size()       { return os_st.mem_address_space_reserve; }
Slice<String> os_args()						{ return slice(os_st.args); }
String os_env(String name) {
	String res = {};
 for(var env : os_st.envs) {
		if(str_eq(name, str_prefix(env, name.size))) {
			res = str_skip(env, name.size + 1);
			break;
		}
	}
	return res;
}

void os_init(Slice<char*> args, char** env) {
	var& g = os_st;
	g.binary_filepath = args[0];
	Loop(i, args.count) array_push(g.args, str_cstr(args[i]));
	u32 i = 0;
	while(env[i]) {array_push(g.envs, str_cstr(env[i])); i++;}
}

void os_exit(i32 code) { os_lnx_exit_group(code); }

u64 os_now_ns() {
	OS_LNX_TimeSpec ts;
	os_lnx_clock_gettime(OS_LNX_ClockId_MONOTONIC, &ts);
	return ts.time_sec*Billion + ts.time_nsec;
}

void os_sleep_ms(u64 ms) { 
	OS_LNX_TimeSpec ts = {
		ts.time_sec = ms / Thousand,
		ts.time_nsec = (ms % Thousand) * Million,
	};
	os_lnx_nanosleep(&ts);
}

void os_sleep_us(u64 us) {
	OS_LNX_TimeSpec ts = {
		ts.time_sec = us / Million,
		ts.time_nsec = (us % Million) * Thousand,
	};
	os_lnx_nanosleep(&ts);
}

void os_console_write(String message, u32 color) {
	String color_str;
	switch(color) {
		case 0: color_str = "\x1b[0m";  break; // Reset
		case 1: color_str = "\x1b[90m"; break; // Gray
		case 2: color_str = "\x1b[36m"; break; // Cyan
		case 3: color_str = "\x1b[32m"; break; // Green
		case 4: color_str = "\x1b[33m"; break; // Yellow
		case 5: color_str = "\x1b[31m"; break; // Red
	}
	i64 res;
	Bytes bytes[] = {
		bytes_from(color_str),
		bytes_from(message),
	};
	os_lnx_writev(OS_LNX_STDOUT_FILENO, slice(bytes), &res);
}

// TODO: remove unpoison but something in my code poisones reserved space?
// Memory ---------------------------
u8* os_reserve(u64 size) {
	atomic_add(&os_st.mem_address_space_reserve, size);
	u8* res;
	os_lnx_mmap(&res, 0, size, OS_LNX_MemProtectionFlag_None, OS_LNX_MapFlag_PRIVATE | OS_LNX_MapFlag_ANONYMOUS);
	asan_unpoison_mem_region(res, size);
	return res;
}
void os_commit(void* ptr, u64 size) {
	atomic_add(&os_st.mem_commited, size);
	os_lnx_mprotect(u64(ptr), size, OS_LNX_MemProtectionFlag_READ | OS_LNX_MemProtectionFlag_WRITE);
	asan_unpoison_mem_region(ptr, size);
}
void os_decommit(void* ptr, u64 size) {
	os_lnx_mprotect(u64(ptr), size, OS_LNX_MemProtectionFlag_None);
}
void os_release(void* ptr, u64 size) {
	os_lnx_munmap(u64(ptr), size);
}

// Files ---------------------------
OS_FileInfo os_lnx_file_properties_from_stat(struct stat fd_stat) {
	OS_FileInfo props = {
		.size = (u64)fd_stat.st_size,
		.modified = (u64)fd_stat.st_mtim.tv_sec*Billion + fd_stat.st_mtim.tv_nsec,
		.created = (u64)fd_stat.st_ctim.tv_sec*Billion + fd_stat.st_ctim.tv_nsec,
	};
	if(fd_stat.st_mode & S_IFDIR) {
		props.flags |= FilePropertyFlag_IsFolder;
	}
	return props;
}

File os_file_open(String path, OS_AccessFlags flags) {
	Scratch scratch;
	String path_c = str_copy(scratch, path);
	int lnx_flags = 0;
	if(flags & OS_AccessFlag_Read && flags & OS_AccessFlag_Write) {
		lnx_flags = O_RDWR;
	}
	else if(flags & OS_AccessFlag_Write) {
		lnx_flags = O_WRONLY;
	}
	else if(flags & OS_AccessFlag_Read) {
		lnx_flags = O_RDONLY;
	}
	if(flags & OS_AccessFlag_Trunc) {
		lnx_flags |= O_TRUNC;
	}
	if(flags & OS_AccessFlag_Append) {
		lnx_flags |= O_APPEND;
	}
	if(flags & (OS_AccessFlag_Write|OS_AccessFlag_Append)) {
		lnx_flags |= O_CREAT;
	}
	int fd = open((char*)path_c.str, lnx_flags, 0755);
	// if(fd == -1) {
	//   String str = strerror(Error);
	//   log_info("%s", str);
	// }
	File handle = {};
	if(fd != -1) {
		handle.v = fd;
	}
	return handle;
}

void os_file_close(File file) {
	if(file.v == 0) { return; }
	int fd = file.v;
	close(fd); 
}

u64 os_file_read(File file, Slice<u8> out_data) {
	if(file.v == 0) { return 0; }
	int fd = file.v;
	u64 read_result = read(fd, out_data.data, out_data.count);
	return read_result;
}

u64 os_file_write(File file, Slice<u8> data) {
	if(file.v == 0) { return 0; }
	int fd = file.v;
	u64 size_written = write(fd, data.data, data.count);
	return size_written;
}

u64 os_file_size(File file) {
	OS_FileInfo props = os_file_properties(file);
	return props.size;
}

OS_FileInfo os_file_properties(File file) {
	if(file.v == 0) { return {}; }
	Scratch scratch;
	struct stat fd_stat = {};
	int fd = file.v;
	int fstat_result = fstat(fd, &fd_stat);
	OS_FileInfo props = {};
	if(fstat_result != -1) {
		props = os_lnx_file_properties_from_stat(fd_stat);
	}
	return props;
}

b32 os_file_path_exists(String path) {
	Scratch scratch;
	String path_c = str_copy(scratch, path);
	struct stat fd_stat = {};
	int stat_result = stat((char*)path_c.str, &fd_stat);
	if(stat_result != -1) {
		return true;
	}
	return false;
}

b32 os_file_path_copy(String src, String dst) {
	b32 result = 0;
	File src_h = os_file_open(src, OS_AccessFlag_Read);
	File dst_h = os_file_open(dst, OS_AccessFlag_Write);
	if(src_h.v != 0 && dst_h.v != 0) {
		OS_FileInfo props = os_file_properties(src_h);
		int src_fd = src_h.v;
		int dst_fd = dst_h.v;
		sendfile(dst_fd, src_fd, nil, props.size);
		result = true;
	}
	os_file_close(src_h);
	os_file_close(dst_h);
	return result;
}

void os_file_path_copy_mtime(String src, String dst) {
	Scratch scratch;
	String src_c = str_copy(scratch, src);
	String dst_c = str_copy(scratch, dst);
	struct stat fd_stat;
	stat((char*)src_c.str, &fd_stat);
	struct timespec times[2];
	times[0] = fd_stat.st_atim;
	times[1] = fd_stat.st_mtim;
	utimensat(AT_FDCWD, (char*)dst_c.str, times, 0);
}

OS_FileInfo os_file_path_properties(String path) {
	Scratch scratch;
	String path_c = str_copy(scratch, path);
	struct stat fd_stat = {};
	stat((char*)path_c.str, &fd_stat);
	OS_FileInfo props = os_lnx_file_properties_from_stat(fd_stat);
	return props;
}

Bytes os_file_path_read_all(Allocator arena, String path) {
	File f = os_file_open(path, OS_AccessFlag_Read);
	u64 file_size = os_file_size(f);
	var buffer = push_buffer_slice(arena, file_size);
	u64 read_size = os_file_read(f, buffer);
	os_file_close(f);
	return {buffer.data, read_size};
}

String os_file_path_read_all_str(Allocator arena, String path) { return str_from_bytes(os_file_path_read_all(arena, path)); }

u64 os_file_path_write_all(String path, Slice<u8> data) {
	File file = os_file_open(path, OS_AccessFlag_Write | OS_AccessFlag_Trunc);
	u64 write_size = os_file_write(file, data);
	os_file_close(file);
	return write_size;
}

u64 os_file_path_mtime(String path) {
	return os_file_path_properties(path).modified;
}

void os_file_path_rename(String path, String new_name) {

}

void os_file_path_remove(String path) {

}

void os_file_path_move(String src, String dst) {

}

// Directory ---------------------------
File os_directory_open(String path) {
	u8* path_c = str_copy_alloca(path);
	DIR* dir = opendir((char*)path_c);
	File res = {};
	if(dir != nil) {
		res.v = u64(dir);
	}
	return res;
}

File os_directory_make(String path) {
	Scratch scratch;
	Loop(i, path.size) {
		if(char_is_slash(path.str[i])) {
			String parent_dir = str_copy(scratch, str_prefix(path, i));
			if(!os_directory_path_exist(parent_dir)) {
				mkdir((char*)parent_dir.str, S_IRWXU);
			}
		}
	}
	File res = {};
	String path_c = str_copy(scratch, path);
	int fd = mkdir((char*)path_c.str, S_IRWXU);
	if(fd != -1) {
		res.v = fd;
	}
	return res;
}

b32 os_directory_path_exist(String path) {
	Scratch scratch;
	String path_c = str_copy(scratch, path);
	os_file_path_properties(path);
	struct stat st;
	b32 success = stat((char*)path_c.str, &st);
	if(success == 0 && S_ISDIR(st.st_mode)) {
		return true;
	}
	return false;
}

OS_Watch os_watch_open(OS_WatchFlags flags) {
	int fd = inotify_init1(IN_NONBLOCK);
	OS_Watch res = {
		.handle = {(u64)fd},
		.flags = flags,
	};
	return res;
}

void os_watch_close(OS_Watch watch) {
	int fd = watch.handle.v;
	close(fd);
}

OS_Descriptor os_watch_attach(OS_Watch watch, String name) {
	Scratch scratch;
	String name_c = str_copy(scratch, name);
	int lnx_flags = 0;
	if(watch.flags & OS_WatchFlag_Create) {
		lnx_flags |= IN_CREATE;
	}
	if(watch.flags & OS_WatchFlag_Delete) {
		lnx_flags |= IN_DELETE;
	}
	if(watch.flags & OS_WatchFlag_Modify) {
		lnx_flags |= IN_MODIFY;
	}
	int watch_fd = watch.handle.v;
	int fd = inotify_add_watch(watch_fd, (char*)name_c.str, lnx_flags);
	OS_Descriptor res = {};
	if(fd != -1) {
		res.v = fd;
	}
	return res;
}

void os_watch_deattach(OS_Watch watch, OS_Descriptor attached) {
	int watch_fd = watch.handle.v;
	int fd = attached.v;
	inotify_rm_watch(watch_fd, fd);
}

Slice<String> os_watch_check(Allocator arena, OS_Watch watch) {
	Slice buf = push_buffer_slice(arena, KB);
	u64 read_size = os_file_read(File{watch.handle.v}, buf);
	if(read_size == -1) {
		return {};
	}
	var strs = array_make<String>(arena);
	int offset = 0;
	while(offset < read_size) {
		struct inotify_event* event = (struct inotify_event*)&buf[offset];
		if(event->len) {
			array_push(strs, str_cstr(event->name));
		}
		offset += sizeof(struct inotify_event) + event->len;
	}
	return slice(strs);
}

// Directory iteration ---------------------------
OS_FileIter* os_file_iter_begin(Allocator arena, String path, OS_FileIterFlags flags) {
	OS_FileIter* base_iter = push_struct(arena, OS_FileIter);
	base_iter->flags = flags;
	OS_LNX_FileIter* iter = (OS_LNX_FileIter*)base_iter->memory;
	String path_c = str_copy(arena, path);
	iter->dir = opendir((char*)path_c.str);
	iter->path = path_c;
	return base_iter;
}

b32 os_file_iter_next(Allocator arena, OS_FileIter* iter, OS_FileInfo* info_out) {
	b32 good = 0;
	OS_LNX_FileIter* lnx_iter = (OS_LNX_FileIter*)iter->memory;
	For {
		// get next entry
		lnx_iter->dp = readdir(lnx_iter->dir);
		good = (lnx_iter->dp != 0);
		if(!good) {
			return false;
		}

		// filter
		b32 filtered = 0;
		struct stat fd_stat;
		String full_path;
		if(good) {
			full_path = strf(arena, "%s/%s", lnx_iter->path, str_cstr(lnx_iter->dp->d_name));
			stat((char*)full_path.str, &fd_stat);
			filtered = ((S_ISDIR(fd_stat.st_mode) && iter->flags & OS_FileIterFlag_SkipFolders) ||
															(S_ISREG(fd_stat.st_mode) && iter->flags & OS_FileIterFlag_SkipFiles) ||
															(lnx_iter->dp->d_name[0] == '.' && lnx_iter->dp->d_name[1] == 0) ||
															(lnx_iter->dp->d_name[0] == '.' && lnx_iter->dp->d_name[1] == '.' && lnx_iter->dp->d_name[2] == 0));
		}

		// write output
		if(good && !filtered) {
			info_out->name = str_path_file(full_path);
			var info = os_lnx_file_properties_from_stat(fd_stat);
			info_out->created = info.created;
			info_out->modified = info.modified;
			info_out->modified = info.modified;
			break;
		}
	}
	return good;
}

void os_file_iter_end(OS_FileIter *iter) {
	OS_LNX_FileIter *lnx_iter = (OS_LNX_FileIter*)iter->memory;
	closedir(lnx_iter->dir);
}

Slice<OS_FileInfo> os_file_iter_directory(Allocator arena, String path, OS_FileIterFlags flags) {
	var file_pathes = array_make<OS_FileInfo>(arena);
	OS_FileIter* it = os_file_iter_begin(arena, path, flags);
	for(OS_FileInfo info = {}; os_file_iter_next(arena, it, &info);) {
		array_push(file_pathes, info);
	}
	os_file_iter_end(it);
	return slice(file_pathes);
}

// Processes ---------------------------
Pid os_process_make(Slice<String> arr) {
	Scratch scratch;
	char** argv = push_array(scratch, char*, arr.count + 1);
	argv[arr.count] = nil;
	Loop(i, arr.count) {
		argv[i] = (char*)arr[i].str;
	}
	pid_t pid = 0;
	int spawn_code = posix_spawnp(&pid, argv[0], nil, nil, argv, nil);
	Pid res = {};
	if(spawn_code == 0) {
		res.v = spawn_code;
	}
	return res;
}

i32 os_process_join(Pid process) {
	int pid = process.v;
	int status;
	waitpid(pid, &status, 0);
	return status;
}

// Threads ---------------------------
struct ThreadCtx {
	void* ctx;
	ThreadEntryPointFn* fn;
};
void* os_thread_entry(void* ctx) {
	ThreadCtx* t_ctx = (ThreadCtx*)ctx;
	t_ctx->fn(t_ctx->ctx);
	return nil;
}

Thread os_thread_make(ThreadEntryPointFn* fn, void* ctx) {
	ThreadCtx t_ctx = {ctx, fn};
	pthread_t thread;
	pthread_create(&thread, nil, os_thread_entry, &t_ctx);
	return {thread};
}

b32 os_thread_join(Thread handle) {
	int join_result = pthread_join(handle.v, 0);
	b32 result = (join_result == 0);
	return result;
}

void os_thread_detach(Thread handle) { pthread_detach(handle.v); }

//////////////////////////////
// Sync primitives
void futex_syscall(Futex* uaddr, u32 futex_op, u32 val, timespec* timeout, u32* uaddr2, u32 val3) {
	syscall(SYS_futex, uaddr, futex_op, val, timeout, uaddr2, val3);
}
void os_futex_wait(Futex* futex, u32 expect_val) {
	futex_syscall(futex, FUTEX_WAIT_PRIVATE, expect_val, nil, nil, 0);
}
void os_futex_wake(Futex* futex, u32 num_waiters) {
	futex_syscall(futex, FUTEX_WAKE_PRIVATE, num_waiters, nil, nil, 0);
}

#define MUTEX_UNLOCKED 0
#define MUTEX_LOCKED 1
#define MUTEX_WAITING 2
void os_mutex_lock(Mutex& m) {
	u32 c = MUTEX_UNLOCKED;
	if(atomic_cmp_swap(&m.futex, &c, MUTEX_LOCKED)) return;
	do {
		if(c == MUTEX_WAITING || atomic_cmp_swap_old(&m.futex, MUTEX_LOCKED, MUTEX_WAITING) != MUTEX_UNLOCKED) {
			os_futex_wait(&m.futex, MUTEX_WAITING);
		}
		c = MUTEX_UNLOCKED;
	} while(!atomic_cmp_swap(&m.futex, &c, MUTEX_WAITING));
}
b32 os_mutex_try_lock(Mutex& m) {
	if(atomic_cmp_set(&m.futex, MUTEX_UNLOCKED, MUTEX_LOCKED)) return true;
	return false;
}
void os_mutex_unlock(Mutex& m) {
	if(atomic_swap(&m.futex, MUTEX_UNLOCKED) == MUTEX_WAITING) {
		os_futex_wake(&m.futex, 1);
	}
}

void os_cond_wait(CondVar& c, Mutex& m) {
	u32 state = atomic_load_explicit(&c.futex, ATOMIC_RELAXED);
	os_mutex_unlock(m);
	os_futex_wait(&c.futex, state);
	os_mutex_lock(m);
}
void os_cond_wake_one(CondVar& c) {
	atomic_inc_explicit(&c.futex, ATOMIC_RELEASE);
	os_futex_wake(&c.futex, 1);
}
void os_cond_wake_all(CondVar& c) {
	atomic_inc_explicit(&c.futex, ATOMIC_RELEASE);
	os_futex_wake(&c.futex, I32_MAX);
}

void os_sem_wait(Semaphore& s) {
	For {
		u32 v = atomic_load(&s.futex);
		while(v > 0) {
			if(atomic_cmp_swap(&s.futex, &v, v - 1)) return;
		}
		os_futex_wait(&s.futex, 0);
	}
}
b32 os_sem_try_wait(Semaphore& s) {
	u32 v = atomic_load(&s.futex);
	while(v > 0) {
		if(atomic_cmp_swap(&s.futex, &v, v - 1)) return true;
	}
	return false;
}
void os_sem_post(Semaphore& s) {
	atomic_inc(&s.futex);
	os_futex_wake(&s.futex, 1);
}

//////////////////////////////
// Lib
Lib os_lib_open(String path) { 
	Scratch scratch;
	String path_c = str_copy(scratch, path);
	void* so = dlopen((char*)path_c.str, RTLD_NOW); 
	Lib res = {(u64)so};
	AssertMsg(res.v, "dlopen failed: %s", str_cstr(dlerror()));
	return res;
}

void os_lib_close(Lib lib) {
	void* so = (void*)lib.v;
	dlclose(so);
}

void* os_lib_get_proc(Lib lib, String name) {
	Scratch scratch;
	String name_c = str_copy(scratch, name);
	void* so = (void*)lib.v;
	void* result = dlsym(so, (char*)name_c.str);
	AssertMsg(result, "dlsym failed: %s", str_cstr(dlerror()));
	return result;
}

#endif
