#include <gtest/gtest.h>
#include "syscall_converter.h"

using namespace riscv_to_x64;

class SyscallConverterTest : public ::testing::Test {
protected:
    SyscallConverter converter;
};

TEST_F(SyscallConverterTest, ConvertReadSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::READ);
    EXPECT_EQ(x64_num, X64Syscall::READ);
}

TEST_F(SyscallConverterTest, ConvertWriteSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::WRITE);
    EXPECT_EQ(x64_num, X64Syscall::WRITE);
}

TEST_F(SyscallConverterTest, ConvertOpenatSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::OPENAT);
    EXPECT_EQ(x64_num, X64Syscall::OPENAT);
}

TEST_F(SyscallConverterTest, ConvertCloseSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::CLOSE);
    EXPECT_EQ(x64_num, X64Syscall::CLOSE);
}

TEST_F(SyscallConverterTest, ConvertLseekSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::LSEEK);
    EXPECT_EQ(x64_num, X64Syscall::LSEEK);
}

TEST_F(SyscallConverterTest, ConvertMmapSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::MMAP);
    EXPECT_EQ(x64_num, X64Syscall::MMAP);
}

TEST_F(SyscallConverterTest, ConvertMunmapSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::MUNMAP);
    EXPECT_EQ(x64_num, X64Syscall::MUNMAP);
}

TEST_F(SyscallConverterTest, ConvertMprotectSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::MPROTECT);
    EXPECT_EQ(x64_num, X64Syscall::MPROTECT);
}

TEST_F(SyscallConverterTest, ConvertBrkSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::BRK);
    EXPECT_EQ(x64_num, X64Syscall::BRK);
}

TEST_F(SyscallConverterTest, ConvertExitSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::EXIT);
    EXPECT_EQ(x64_num, X64Syscall::EXIT);
}

TEST_F(SyscallConverterTest, ConvertExitGroupSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::EXIT_GROUP);
    EXPECT_EQ(x64_num, X64Syscall::EXIT_GROUP);
}

TEST_F(SyscallConverterTest, ConvertCloneSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::CLONE);
    EXPECT_EQ(x64_num, X64Syscall::CLONE);
}

TEST_F(SyscallConverterTest, ConvertExecveSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::EXECVE);
    EXPECT_EQ(x64_num, X64Syscall::EXECVE);
}

TEST_F(SyscallConverterTest, ConvertWait4Syscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::WAIT4);
    EXPECT_EQ(x64_num, X64Syscall::WAIT4);
}

TEST_F(SyscallConverterTest, ConvertKillSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::KILL);
    EXPECT_EQ(x64_num, X64Syscall::KILL);
}

TEST_F(SyscallConverterTest, ConvertGetpidSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::GETPID);
    EXPECT_EQ(x64_num, X64Syscall::GETPID);
}

TEST_F(SyscallConverterTest, ConvertGetuidSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::GETUID);
    EXPECT_EQ(x64_num, X64Syscall::GETUID);
}

TEST_F(SyscallConverterTest, ConvertUnknownSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(999999);
    EXPECT_EQ(x64_num, -1);
    EXPECT_FALSE(converter.getLastError().empty());
}

TEST_F(SyscallConverterTest, GetSyscallNameRead) {
    std::string name = converter.getSyscallName(RiscVSyscall::READ);
    EXPECT_EQ(name, "read");
}

TEST_F(SyscallConverterTest, GetSyscallNameWrite) {
    std::string name = converter.getSyscallName(RiscVSyscall::WRITE);
    EXPECT_EQ(name, "write");
}

TEST_F(SyscallConverterTest, GetSyscallNameUnknown) {
    std::string name = converter.getSyscallName(999999);
    EXPECT_EQ(name, "unknown");
}

TEST_F(SyscallConverterTest, IsFileOpSyscall) {
    EXPECT_TRUE(converter.isFileOpSyscall(RiscVSyscall::READ));
    EXPECT_TRUE(converter.isFileOpSyscall(RiscVSyscall::WRITE));
    EXPECT_TRUE(converter.isFileOpSyscall(RiscVSyscall::OPENAT));
    EXPECT_TRUE(converter.isFileOpSyscall(RiscVSyscall::CLOSE));
}

TEST_F(SyscallConverterTest, IsProcessOpSyscall) {
    EXPECT_TRUE(converter.isProcessOpSyscall(RiscVSyscall::CLONE));
    EXPECT_TRUE(converter.isProcessOpSyscall(RiscVSyscall::EXECVE));
    EXPECT_TRUE(converter.isProcessOpSyscall(RiscVSyscall::EXIT));
    EXPECT_TRUE(converter.isProcessOpSyscall(RiscVSyscall::GETPID));
}

TEST_F(SyscallConverterTest, IsMemoryOpSyscall) {
    EXPECT_TRUE(converter.isMemoryOpSyscall(RiscVSyscall::MMAP));
    EXPECT_TRUE(converter.isMemoryOpSyscall(RiscVSyscall::MUNMAP));
    EXPECT_TRUE(converter.isMemoryOpSyscall(RiscVSyscall::MPROTECT));
    EXPECT_TRUE(converter.isMemoryOpSyscall(RiscVSyscall::BRK));
}

TEST_F(SyscallConverterTest, IsSignalOpSyscall) {
    EXPECT_TRUE(converter.isSignalOpSyscall(RiscVSyscall::KILL));
    EXPECT_TRUE(converter.isSignalOpSyscall(RiscVSyscall::RT_SIGACTION));
    EXPECT_TRUE(converter.isSignalOpSyscall(RiscVSyscall::RT_SIGPROCMASK));
}

TEST_F(SyscallConverterTest, ConvertSyscallArgsRead) {
    SyscallArgs args;
    args.syscall_num = RiscVSyscall::READ;
    args.args[0] = 3;
    args.args[1] = 0x1000;
    args.args[2] = 100;
    
    EXPECT_TRUE(converter.convertSyscallArgs(RiscVSyscall::READ, args));
    EXPECT_EQ(args.syscall_num, X64Syscall::READ);
}

TEST_F(SyscallConverterTest, ConvertSyscallArgsWrite) {
    SyscallArgs args;
    args.syscall_num = RiscVSyscall::WRITE;
    args.args[0] = 1;
    args.args[1] = 0x2000;
    args.args[2] = 50;
    
    EXPECT_TRUE(converter.convertSyscallArgs(RiscVSyscall::WRITE, args));
    EXPECT_EQ(args.syscall_num, X64Syscall::WRITE);
}

TEST_F(SyscallConverterTest, ConvertSyscallArgsMmap) {
    SyscallArgs args;
    args.syscall_num = RiscVSyscall::MMAP;
    args.args[0] = 0;
    args.args[1] = 4096;
    args.args[2] = 0x3;
    args.args[3] = 0x22;
    args.args[4] = -1;
    args.args[5] = 0;
    
    EXPECT_TRUE(converter.convertSyscallArgs(RiscVSyscall::MMAP, args));
    EXPECT_EQ(args.syscall_num, X64Syscall::MMAP);
}

TEST_F(SyscallConverterTest, ConvertSyscallArgsExit) {
    SyscallArgs args;
    args.syscall_num = RiscVSyscall::EXIT;
    args.args[0] = 0;
    
    EXPECT_TRUE(converter.convertSyscallArgs(RiscVSyscall::EXIT, args));
    EXPECT_EQ(args.syscall_num, X64Syscall::EXIT);
}

TEST_F(SyscallConverterTest, GetSyscallMappingValid) {
    const SyscallMapping* mapping = converter.getSyscallMapping(RiscVSyscall::READ);
    ASSERT_NE(mapping, nullptr);
    EXPECT_EQ(mapping->riscv_num, RiscVSyscall::READ);
    EXPECT_EQ(mapping->x64_num, X64Syscall::READ);
    EXPECT_EQ(mapping->name, "read");
    EXPECT_TRUE(mapping->is_file_op);
}

TEST_F(SyscallConverterTest, GetSyscallMappingInvalid) {
    const SyscallMapping* mapping = converter.getSyscallMapping(999999);
    EXPECT_EQ(mapping, nullptr);
}

TEST_F(SyscallConverterTest, ConvertFstatSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::NEWFSTAT);
    EXPECT_EQ(x64_num, X64Syscall::FSTAT);
}

TEST_F(SyscallConverterTest, ConvertGettimeofdaySyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::GETTIMEOFDAY);
    EXPECT_EQ(x64_num, X64Syscall::GETTIMEOFDAY);
}

TEST_F(SyscallConverterTest, ConvertClockGettimeSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::CLOCK_GETTIME);
    EXPECT_EQ(x64_num, X64Syscall::CLOCK_GETTIME);
}

TEST_F(SyscallConverterTest, ConvertNanosleepSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::NANOSLEEP);
    EXPECT_EQ(x64_num, X64Syscall::NANOSLEEP);
}

TEST_F(SyscallConverterTest, ConvertFutexSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::FUTEX);
    EXPECT_EQ(x64_num, X64Syscall::FUTEX);
}

TEST_F(SyscallConverterTest, ConvertSchedYieldSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::SCHED_YIELD);
    EXPECT_EQ(x64_num, X64Syscall::SCHED_YIELD);
}

TEST_F(SyscallConverterTest, ConvertDupSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::DUP);
    EXPECT_EQ(x64_num, X64Syscall::DUP);
}

TEST_F(SyscallConverterTest, ConvertDup3Syscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::DUP3);
    EXPECT_EQ(x64_num, X64Syscall::DUP3);
}

TEST_F(SyscallConverterTest, ConvertPipe2Syscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::PIPE2);
    EXPECT_EQ(x64_num, X64Syscall::PIPE2);
}

TEST_F(SyscallConverterTest, ConvertGetcwdSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::GETCWD);
    EXPECT_EQ(x64_num, X64Syscall::GETCWD);
}

TEST_F(SyscallConverterTest, ConvertChdirSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::CHDIR);
    EXPECT_EQ(x64_num, X64Syscall::CHDIR);
}

TEST_F(SyscallConverterTest, ConvertUnameSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::UNAME);
    EXPECT_EQ(x64_num, X64Syscall::UNAME);
}

TEST_F(SyscallConverterTest, ConvertSysinfoSyscall) {
    int64_t x64_num = converter.convertSyscallNumber(RiscVSyscall::SYSINFO);
    EXPECT_EQ(x64_num, X64Syscall::SYSINFO);
}

TEST_F(SyscallConverterTest, MultipleConversions) {
    EXPECT_EQ(converter.convertSyscallNumber(RiscVSyscall::READ), X64Syscall::READ);
    EXPECT_EQ(converter.convertSyscallNumber(RiscVSyscall::WRITE), X64Syscall::WRITE);
    EXPECT_EQ(converter.convertSyscallNumber(RiscVSyscall::OPENAT), X64Syscall::OPENAT);
    EXPECT_EQ(converter.convertSyscallNumber(RiscVSyscall::CLOSE), X64Syscall::CLOSE);
    EXPECT_EQ(converter.convertSyscallNumber(RiscVSyscall::MMAP), X64Syscall::MMAP);
}
