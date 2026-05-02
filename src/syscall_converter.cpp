#include "syscall_converter.h"
#include <unordered_map>
#include <cstring>
#include <algorithm>

namespace riscv_to_x64 {

class SyscallConverter::Impl {
public:
    std::unordered_map<int64_t, SyscallMapping> syscall_map;
    std::string last_error;
    
    void addMapping(int64_t riscv_num, int64_t x64_num, const std::string& name,
                    bool is_file_op, bool is_process_op, bool is_memory_op, bool is_signal_op) {
        SyscallMapping mapping;
        mapping.riscv_num = riscv_num;
        mapping.x64_num = x64_num;
        mapping.name = name;
        mapping.needs_conversion = (riscv_num != x64_num);
        mapping.is_file_op = is_file_op;
        mapping.is_process_op = is_process_op;
        mapping.is_memory_op = is_memory_op;
        mapping.is_signal_op = is_signal_op;
        syscall_map[riscv_num] = mapping;
    }
    
    void initializeMappings() {
        addMapping(RiscVSyscall::READ, X64Syscall::READ, "read", true, false, false, false);
        addMapping(RiscVSyscall::WRITE, X64Syscall::WRITE, "write", true, false, false, false);
        addMapping(RiscVSyscall::OPENAT, X64Syscall::OPENAT, "openat", true, false, false, false);
        addMapping(RiscVSyscall::CLOSE, X64Syscall::CLOSE, "close", true, false, false, false);
        addMapping(RiscVSyscall::LSEEK, X64Syscall::LSEEK, "lseek", true, false, false, false);
        addMapping(RiscVSyscall::NEWFSTAT, X64Syscall::FSTAT, "fstat", true, false, false, false);
        addMapping(RiscVSyscall::NEWFSTATAT, X64Syscall::NEWFSTATAT, "fstatat", true, false, false, false);
        addMapping(RiscVSyscall::GETDENTS64, X64Syscall::GETDENTS, "getdents64", true, false, false, false);
        addMapping(RiscVSyscall::PREAD64, X64Syscall::PREAD64, "pread64", true, false, false, false);
        addMapping(RiscVSyscall::PWRITE64, X64Syscall::PWRITE64, "pwrite64", true, false, false, false);
        addMapping(RiscVSyscall::READV, X64Syscall::READV, "readv", true, false, false, false);
        addMapping(RiscVSyscall::WRITEV, X64Syscall::WRITEV, "writev", true, false, false, false);
        addMapping(RiscVSyscall::PREADV, X64Syscall::PREADV, "preadv", true, false, false, false);
        addMapping(RiscVSyscall::PWRITEV, X64Syscall::PWRITEV, "pwritev", true, false, false, false);
        addMapping(RiscVSyscall::FSYNC, X64Syscall::FSYNC, "fsync", true, false, false, false);
        addMapping(RiscVSyscall::FDATASYNC, X64Syscall::FDATASYNC, "fdatasync", true, false, false, false);
        addMapping(RiscVSyscall::TRUNCATE, X64Syscall::TRUNCATE, "truncate", true, false, false, false);
        addMapping(RiscVSyscall::FTRUNCATE, X64Syscall::FTRUNCATE, "ftruncate", true, false, false, false);
        addMapping(RiscVSyscall::DUP, X64Syscall::DUP, "dup", true, false, false, false);
        addMapping(RiscVSyscall::DUP3, X64Syscall::DUP3, "dup3", true, false, false, false);
        addMapping(RiscVSyscall::FCNTL, X64Syscall::FCNTL, "fcntl", true, false, false, false);
        addMapping(RiscVSyscall::IOCTL, X64Syscall::IOCTL, "ioctl", true, false, false, false);
        addMapping(RiscVSyscall::FLOCK, X64Syscall::FLOCK, "flock", true, false, false, false);
        
        addMapping(RiscVSyscall::MMAP, X64Syscall::MMAP, "mmap", false, false, true, false);
        addMapping(RiscVSyscall::MUNMAP, X64Syscall::MUNMAP, "munmap", false, false, true, false);
        addMapping(RiscVSyscall::MPROTECT, X64Syscall::MPROTECT, "mprotect", false, false, true, false);
        addMapping(RiscVSyscall::BRK, X64Syscall::BRK, "brk", false, false, true, false);
        addMapping(RiscVSyscall::MREMAP, X64Syscall::MREMAP, "mremap", false, false, true, false);
        
        addMapping(RiscVSyscall::CLONE, X64Syscall::CLONE, "clone", false, true, false, false);
        addMapping(RiscVSyscall::EXECVE, X64Syscall::EXECVE, "execve", false, true, false, false);
        addMapping(RiscVSyscall::EXIT, X64Syscall::EXIT, "exit", false, true, false, false);
        addMapping(RiscVSyscall::EXIT_GROUP, X64Syscall::EXIT_GROUP, "exit_group", false, true, false, false);
        addMapping(RiscVSyscall::WAIT4, X64Syscall::WAIT4, "wait4", false, true, false, false);
        addMapping(RiscVSyscall::WAITID, X64Syscall::WAITID, "waitid", false, true, false, false);
        addMapping(RiscVSyscall::GETPID, X64Syscall::GETPID, "getpid", false, true, false, false);
        addMapping(RiscVSyscall::GETPPID, X64Syscall::GETPPID, "getppid", false, true, false, false);
        addMapping(RiscVSyscall::GETTID, X64Syscall::GETTID, "gettid", false, true, false, false);
        addMapping(RiscVSyscall::SET_TID_ADDRESS, X64Syscall::SET_TID_ADDRESS, "set_tid_address", false, true, false, false);
        
        addMapping(RiscVSyscall::KILL, X64Syscall::KILL, "kill", false, false, false, true);
        addMapping(RiscVSyscall::TKILL, X64Syscall::TKILL, "tkill", false, false, false, true);
        addMapping(RiscVSyscall::TGKILL, X64Syscall::TGKILL, "tgkill", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGACTION, X64Syscall::RT_SIGACTION, "rt_sigaction", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGPROCMASK, X64Syscall::RT_SIGPROCMASK, "rt_sigprocmask", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGPENDING, X64Syscall::RT_SIGPENDING, "rt_sigpending", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGTIMEDWAIT, X64Syscall::RT_SIGTIMEDWAIT, "rt_sigtimedwait", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGQUEUEINFO, X64Syscall::RT_SIGQUEUEINFO, "rt_sigqueueinfo", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGRETURN, X64Syscall::RT_SIGRETURN, "rt_sigreturn", false, false, false, true);
        addMapping(RiscVSyscall::RT_SIGSUSPEND, X64Syscall::RT_SIGSUSPEND, "rt_sigsuspend", false, false, false, true);
        addMapping(RiscVSyscall::SIGALTSTACK, X64Syscall::SIGALTSTACK, "sigaltstack", false, false, false, true);
        
        addMapping(RiscVSyscall::GETCWD, X64Syscall::GETCWD, "getcwd", true, false, false, false);
        addMapping(RiscVSyscall::CHDIR, X64Syscall::CHDIR, "chdir", true, false, false, false);
        addMapping(RiscVSyscall::FCHDIR, X64Syscall::FCHDIR, "fchdir", true, false, false, false);
        addMapping(RiscVSyscall::MKDIRAT, X64Syscall::MKDIRAT, "mkdirat", true, false, false, false);
        addMapping(RiscVSyscall::UNLINKAT, X64Syscall::UNLINKAT, "unlinkat", true, false, false, false);
        addMapping(RiscVSyscall::RENAMEAT, X64Syscall::RENAMEAT, "renameat", true, false, false, false);
        addMapping(RiscVSyscall::LINKAT, X64Syscall::LINKAT, "linkat", true, false, false, false);
        addMapping(RiscVSyscall::SYMLINKAT, X64Syscall::SYMLINKAT, "symlinkat", true, false, false, false);
        addMapping(RiscVSyscall::READLINKAT, X64Syscall::READLINKAT, "readlinkat", true, false, false, false);
        addMapping(RiscVSyscall::FCHMOD, X64Syscall::FCHMOD, "fchmod", true, false, false, false);
        addMapping(RiscVSyscall::FCHMODAT, X64Syscall::FCHMODAT, "fchmodat", true, false, false, false);
        addMapping(RiscVSyscall::FCHOWN, X64Syscall::FCHOWN, "fchown", true, false, false, false);
        addMapping(RiscVSyscall::FCHOWNAT, X64Syscall::FCHOWNAT, "fchownat", true, false, false, false);
        addMapping(RiscVSyscall::FACCESSAT, X64Syscall::FACCESSAT, "faccessat", true, false, false, false);
        addMapping(RiscVSyscall::PIPE2, X64Syscall::PIPE2, "pipe2", true, false, false, false);
        addMapping(RiscVSyscall::SENDFILE, X64Syscall::SENDFILE, "sendfile", true, false, false, false);
        addMapping(RiscVSyscall::SPLICE, X64Syscall::SPLICE, "splice", true, false, false, false);
        addMapping(RiscVSyscall::TEE, X64Syscall::TEE, "tee", true, false, false, false);
        addMapping(RiscVSyscall::VSPLICE, X64Syscall::VMSPLICE, "vmsplice", true, false, false, false);
        
        addMapping(RiscVSyscall::GETUID, X64Syscall::GETUID, "getuid", false, true, false, false);
        addMapping(RiscVSyscall::GETEUID, X64Syscall::GETEUID, "geteuid", false, true, false, false);
        addMapping(RiscVSyscall::GETGID, X64Syscall::GETGID, "getgid", false, true, false, false);
        addMapping(RiscVSyscall::GETEGID, X64Syscall::GETEGID, "getegid", false, true, false, false);
        addMapping(RiscVSyscall::SETUID, X64Syscall::SETUID, "setuid", false, true, false, false);
        addMapping(RiscVSyscall::SETGID, X64Syscall::SETGID, "setgid", false, true, false, false);
        addMapping(RiscVSyscall::SETREUID, X64Syscall::SETREUID, "setreuid", false, true, false, false);
        addMapping(RiscVSyscall::SETREGID, X64Syscall::SETREGID, "setregid", false, true, false, false);
        addMapping(RiscVSyscall::SETRESUID, X64Syscall::SETRESUID, "setresuid", false, true, false, false);
        addMapping(RiscVSyscall::GETRESUID, X64Syscall::GETRESUID, "getresuid", false, true, false, false);
        addMapping(RiscVSyscall::SETRESGID, X64Syscall::SETRESGID, "setresgid", false, true, false, false);
        addMapping(RiscVSyscall::GETRESGID, X64Syscall::GETRESGID, "getresgid", false, true, false, false);
        addMapping(RiscVSyscall::SETFSUID, X64Syscall::SETFSUID, "setfsuid", false, true, false, false);
        addMapping(RiscVSyscall::SETFSGID, X64Syscall::SETFSGID, "setfsgid", false, true, false, false);
        
        addMapping(RiscVSyscall::NANOSLEEP, X64Syscall::NANOSLEEP, "nanosleep", false, true, false, false);
        addMapping(RiscVSyscall::GETITIMER, X64Syscall::GETITIMER, "getitimer", false, true, false, false);
        addMapping(RiscVSyscall::SETITIMER, X64Syscall::SETITIMER, "setitimer", false, true, false, false);
        addMapping(RiscVSyscall::GETTIMEOFDAY, X64Syscall::GETTIMEOFDAY, "gettimeofday", false, true, false, false);
        addMapping(RiscVSyscall::SETTIMEOFDAY, X64Syscall::SETTIMEOFDAY, "settimeofday", false, true, false, false);
        addMapping(RiscVSyscall::CLOCK_GETTIME, X64Syscall::CLOCK_GETTIME, "clock_gettime", false, true, false, false);
        addMapping(RiscVSyscall::CLOCK_SETTIME, X64Syscall::CLOCK_SETTIME, "clock_settime", false, true, false, false);
        addMapping(RiscVSyscall::CLOCK_GETRES, X64Syscall::CLOCK_GETRES, "clock_getres", false, true, false, false);
        addMapping(RiscVSyscall::CLOCK_NANOSLEEP, X64Syscall::CLOCK_NANOSLEEP, "clock_nanosleep", false, true, false, false);
        
        addMapping(RiscVSyscall::SCHED_YIELD, X64Syscall::SCHED_YIELD, "sched_yield", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_SETPARAM, X64Syscall::SCHED_SETPARAM, "sched_setparam", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_GETPARAM, X64Syscall::SCHED_GETPARAM, "sched_getparam", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_SETSCHEDULER, X64Syscall::SCHED_SETSCHEDULER, "sched_setscheduler", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_GETSCHEDULER, X64Syscall::SCHED_GETSCHEDULER, "sched_getscheduler", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_GET_PRIORITY_MAX, X64Syscall::SCHED_GET_PRIORITY_MAX, "sched_get_priority_max", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_GET_PRIORITY_MIN, X64Syscall::SCHED_GET_PRIORITY_MIN, "sched_get_priority_min", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_RR_GET_INTERVAL, X64Syscall::SCHED_RR_GET_INTERVAL, "sched_rr_get_interval", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_SETAFFINITY, X64Syscall::_SCHED_SETAFFINITY, "sched_setaffinity", false, true, false, false);
        addMapping(RiscVSyscall::SCHED_GETAFFINITY, X64Syscall::SCHED_GETAFFINITY, "sched_getaffinity", false, true, false, false);
        
        addMapping(RiscVSyscall::FUTEX, X64Syscall::FUTEX, "futex", false, true, false, false);
        addMapping(RiscVSyscall::SET_ROBUST_LIST, X64Syscall::SET_ROBUST_LIST, "set_robust_list", false, true, false, false);
        addMapping(RiscVSyscall::GET_ROBUST_LIST, X64Syscall::GET_ROBUST_LIST, "get_robust_list", false, true, false, false);
        
        addMapping(RiscVSyscall::PRCTL, X64Syscall::PRCTL, "prctl", false, true, false, false);
        addMapping(RiscVSyscall::ARCH_PRCTL, X64Syscall::ARCH_PRCTL, "arch_prctl", false, true, false, false);
        addMapping(RiscVSyscall::UNAME, X64Syscall::UNAME, "uname", false, true, false, false);
        addMapping(RiscVSyscall::SYSINFO, X64Syscall::SYSINFO, "sysinfo", false, true, false, false);
        addMapping(RiscVSyscall::TIMES, X64Syscall::TIMES, "times", false, true, false, false);
        addMapping(RiscVSyscall::GETRUSAGE, X64Syscall::GETRUSAGE, "getrusage", false, true, false, false);
        addMapping(RiscVSyscall::GETRLIMIT, X64Syscall::GETRLIMIT, "getrlimit", false, true, false, false);
        addMapping(RiscVSyscall::SETRLIMIT, X64Syscall::SETRLIMIT, "setrlimit", false, true, false, false);
        addMapping(RiscVSyscall::UMASK, X64Syscall::UMASK, "umask", false, true, false, false);
        
        addMapping(RiscVSyscall::EPOLL_CREATE1, X64Syscall::EPOLL_CREATE1, "epoll_create1", true, false, false, false);
        addMapping(RiscVSyscall::EPOLL_CTL, X64Syscall::EPOLL_CTL, "epoll_ctl", true, false, false, false);
        addMapping(RiscVSyscall::EPOLL_PWAIT, X64Syscall::EPOLL_PWAIT, "epoll_pwait", true, false, false, false);
        addMapping(RiscVSyscall::EVENTFD2, X64Syscall::EVENTFD2, "eventfd2", true, false, false, false);
        addMapping(RiscVSyscall::TIMERFD_CREATE, X64Syscall::TIMERFD_CREATE, "timerfd_create", true, false, false, false);
        addMapping(RiscVSyscall::TIMERFD_SETTIME, X64Syscall::TIMERFD_SETTIME, "timerfd_settime", true, false, false, false);
        addMapping(RiscVSyscall::TIMERFD_GETTIME, X64Syscall::TIMERFD_GETTIME, "timerfd_gettime", true, false, false, false);
        addMapping(RiscVSyscall::SIGNALFD4, X64Syscall::SIGNOTIFYFD4, "signalfd4", true, false, false, true);
        
        addMapping(RiscVSyscall::PSELECT6, X64Syscall::PSELECT6, "pselect6", true, false, false, false);
        addMapping(RiscVSyscall::PPOLL, X64Syscall::PPOLL, "ppoll", true, false, false, false);
        addMapping(RiscVSyscall::SYNC, X64Syscall::SYNC, "sync", true, false, false, false);
        addMapping(RiscVSyscall::SYNC_FILE_RANGE, X64Syscall::SYNC_FILE_RANGE, "sync_file_range", true, false, false, false);
        addMapping(RiscVSyscall::FALLOCATE, X64Syscall::FALLOCATE, "fallocate", true, false, false, false);
        addMapping(RiscVSyscall::UTIMENSAT, X64Syscall::UTIMENSAT, "utimensat", true, false, false, false);
    }
};

SyscallConverter::SyscallConverter() : pImpl(new Impl()) {
    pImpl->initializeMappings();
}

SyscallConverter::~SyscallConverter() {
    delete pImpl;
}

int64_t SyscallConverter::convertSyscallNumber(int64_t riscv_syscall_num) {
    auto it = pImpl->syscall_map.find(riscv_syscall_num);
    if (it != pImpl->syscall_map.end()) {
        return it->second.x64_num;
    }
    pImpl->last_error = "Unknown RISC-V syscall number: " + std::to_string(riscv_syscall_num);
    return -1;
}

bool SyscallConverter::convertSyscallArgs(int64_t riscv_syscall_num, SyscallArgs& args) {
    if (isFileOpSyscall(riscv_syscall_num)) {
        return convertFileOpSyscall(args);
    } else if (isProcessOpSyscall(riscv_syscall_num)) {
        return convertProcessOpSyscall(args);
    } else if (isMemoryOpSyscall(riscv_syscall_num)) {
        return convertMemoryOpSyscall(args);
    } else if (isSignalOpSyscall(riscv_syscall_num)) {
        return convertSignalOpSyscall(args);
    }
    return true;
}

bool SyscallConverter::convertFileOpSyscall(SyscallArgs& args) {
    int64_t riscv_num = args.syscall_num;
    
    switch (riscv_num) {
        case RiscVSyscall::OPENAT:
            return convertOpenat(args);
        case RiscVSyscall::CLOSE:
            return convertClose(args);
        case RiscVSyscall::READ:
            return convertRead(args);
        case RiscVSyscall::WRITE:
            return convertWrite(args);
        case RiscVSyscall::LSEEK:
            return convertLseek(args);
        case RiscVSyscall::NEWFSTAT:
            return convertFstat(args);
        default:
            args.syscall_num = convertSyscallNumber(riscv_num);
            return args.syscall_num != -1;
    }
}

bool SyscallConverter::convertProcessOpSyscall(SyscallArgs& args) {
    int64_t riscv_num = args.syscall_num;
    
    switch (riscv_num) {
        case RiscVSyscall::CLONE:
            return convertClone(args);
        case RiscVSyscall::EXECVE:
            return convertExecve(args);
        case RiscVSyscall::EXIT:
        case RiscVSyscall::EXIT_GROUP:
            return convertExit(args);
        case RiscVSyscall::WAIT4:
            return convertWait4(args);
        default:
            args.syscall_num = convertSyscallNumber(riscv_num);
            return args.syscall_num != -1;
    }
}

bool SyscallConverter::convertMemoryOpSyscall(SyscallArgs& args) {
    int64_t riscv_num = args.syscall_num;
    
    switch (riscv_num) {
        case RiscVSyscall::MMAP:
            return convertMmap(args);
        case RiscVSyscall::MUNMAP:
            return convertMunmap(args);
        case RiscVSyscall::MPROTECT:
            return convertMprotect(args);
        case RiscVSyscall::BRK:
            return convertBrk(args);
        default:
            args.syscall_num = convertSyscallNumber(riscv_num);
            return args.syscall_num != -1;
    }
}

bool SyscallConverter::convertSignalOpSyscall(SyscallArgs& args) {
    int64_t riscv_num = args.syscall_num;
    
    switch (riscv_num) {
        case RiscVSyscall::KILL:
            return convertKill(args);
        case RiscVSyscall::RT_SIGACTION:
            return convertRtSigaction(args);
        case RiscVSyscall::RT_SIGPROCMASK:
            return convertRtSigprocmask(args);
        case RiscVSyscall::SIGALTSTACK:
            return convertSigaltstack(args);
        default:
            args.syscall_num = convertSyscallNumber(riscv_num);
            return args.syscall_num != -1;
    }
}

const SyscallMapping* SyscallConverter::getSyscallMapping(int64_t riscv_syscall_num) const {
    auto it = pImpl->syscall_map.find(riscv_syscall_num);
    if (it != pImpl->syscall_map.end()) {
        return &it->second;
    }
    return nullptr;
}

bool SyscallConverter::isFileOpSyscall(int64_t riscv_syscall_num) const {
    auto mapping = getSyscallMapping(riscv_syscall_num);
    return mapping && mapping->is_file_op;
}

bool SyscallConverter::isProcessOpSyscall(int64_t riscv_syscall_num) const {
    auto mapping = getSyscallMapping(riscv_syscall_num);
    return mapping && mapping->is_process_op;
}

bool SyscallConverter::isMemoryOpSyscall(int64_t riscv_syscall_num) const {
    auto mapping = getSyscallMapping(riscv_syscall_num);
    return mapping && mapping->is_memory_op;
}

bool SyscallConverter::isSignalOpSyscall(int64_t riscv_syscall_num) const {
    auto mapping = getSyscallMapping(riscv_syscall_num);
    return mapping && mapping->is_signal_op;
}

std::string SyscallConverter::getSyscallName(int64_t riscv_syscall_num) const {
    auto mapping = getSyscallMapping(riscv_syscall_num);
    if (mapping) {
        return mapping->name;
    }
    return "unknown";
}

std::string SyscallConverter::getLastError() const {
    return pImpl->last_error;
}

bool SyscallConverter::convertOpenat(SyscallArgs& args) {
    args.syscall_num = X64Syscall::OPENAT;
    return true;
}

bool SyscallConverter::convertClose(SyscallArgs& args) {
    args.syscall_num = X64Syscall::CLOSE;
    return true;
}

bool SyscallConverter::convertRead(SyscallArgs& args) {
    args.syscall_num = X64Syscall::READ;
    return true;
}

bool SyscallConverter::convertWrite(SyscallArgs& args) {
    args.syscall_num = X64Syscall::WRITE;
    return true;
}

bool SyscallConverter::convertLseek(SyscallArgs& args) {
    args.syscall_num = X64Syscall::LSEEK;
    return true;
}

bool SyscallConverter::convertFstat(SyscallArgs& args) {
    args.syscall_num = X64Syscall::FSTAT;
    return true;
}

bool SyscallConverter::convertMmap(SyscallArgs& args) {
    args.syscall_num = X64Syscall::MMAP;
    return true;
}

bool SyscallConverter::convertMunmap(SyscallArgs& args) {
    args.syscall_num = X64Syscall::MUNMAP;
    return true;
}

bool SyscallConverter::convertMprotect(SyscallArgs& args) {
    args.syscall_num = X64Syscall::MPROTECT;
    return true;
}

bool SyscallConverter::convertBrk(SyscallArgs& args) {
    args.syscall_num = X64Syscall::BRK;
    return true;
}

bool SyscallConverter::convertClone(SyscallArgs& args) {
    args.syscall_num = X64Syscall::CLONE;
    return true;
}

bool SyscallConverter::convertExecve(SyscallArgs& args) {
    args.syscall_num = X64Syscall::EXECVE;
    return true;
}

bool SyscallConverter::convertExit(SyscallArgs& args) {
    args.syscall_num = X64Syscall::EXIT;
    return true;
}

bool SyscallConverter::convertWait4(SyscallArgs& args) {
    args.syscall_num = X64Syscall::WAIT4;
    return true;
}

bool SyscallConverter::convertKill(SyscallArgs& args) {
    args.syscall_num = X64Syscall::KILL;
    return true;
}

bool SyscallConverter::convertRtSigaction(SyscallArgs& args) {
    args.syscall_num = X64Syscall::RT_SIGACTION;
    return true;
}

bool SyscallConverter::convertRtSigprocmask(SyscallArgs& args) {
    args.syscall_num = X64Syscall::RT_SIGPROCMASK;
    return true;
}

bool SyscallConverter::convertSigaltstack(SyscallArgs& args) {
    args.syscall_num = X64Syscall::SIGALTSTACK;
    return true;
}

}
