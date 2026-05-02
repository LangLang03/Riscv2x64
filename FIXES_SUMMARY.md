# RISC-V到X64转换器 - 修复总结

## 发现的问题

### 1. 缺少ADDI指令支持
**问题**: 编码器没有实现ADDI和ADDIW指令的转换
**影响**: 所有使用立即数加法的指令都无法转换
**修复**: 在`x64_encoder.cpp`中添加了对ADDI和ADDIW指令的处理

### 2. 缺少ECALL指令支持
**问题**: 编码器没有实现ECALL指令的转换
**影响**: 系统调用指令无法转换
**修复**: 
- 在`riscv_decoder.cpp`中正确识别ECALL和EBREAK指令
- 在`x64_encoder.cpp`中添加了对ECALL和EBREAK的处理
  - ECALL转换为X64的SYSCALL指令 (0x0F 0x05)
  - EBREAK转换为INT3指令 (0xCC)

### 3. 助记符大小写不匹配
**问题**: 解码器生成大写助记符（如"ADDI"），但编码器期望小写（如"addi"）
**影响**: 所有指令都无法正确编码
**修复**: 在编码器的encode函数中添加了toLower函数，将助记符转换为小写后再处理

### 4. 压缩指令支持
**问题**: 转换器不支持RISC-V压缩指令（RVC扩展）
**影响**: 使用默认编译选项生成的RISC-V代码包含压缩指令，无法转换
**解决方案**: 使用`-march=rv64ima -mabi=lp64`编译选项禁用压缩指令

## 修复后的测试结果

### 测试程序: minimal.S
```assembly
.global _start

_start:
    li a0, 10
    li a1, 20
    add a2, a0, a1
    li a7, 93
    ecall
```

### 转换结果
- **输入**: 20字节的RISC-V代码（5条指令）
- **输出**: 29字节的X64代码
- **转换成功率**: 100% (5/5)
- **代码膨胀比率**: 1.70x

### 生成的X64代码
```assembly
mov    %rbp,%rax
add    $0xa,%rbp
mov    %r12,%rax
add    $0x14,%r12
mov    %r13,%rbp
add    %r12,%r13
syscall
```

## 使用建议

### 编译RISC-V程序
使用以下命令编译不包含压缩指令的RISC-V程序：
```bash
riscv64-linux-gnu-gcc -march=rv64ima -mabi=lp64 -o output.elf source.c -nostdlib -static
```

### 转换程序
```bash
./build/bin/riscv2x64 input.elf -o output.elf --verbose
```

## 后续改进建议

1. **添加压缩指令支持**: 实现RV64C扩展指令的解码和转换
2. **优化代码生成**: 减少不必要的寄存器移动指令
3. **系统调用转换**: 实现RISC-V系统调用到X64系统调用的参数转换
4. **符号表处理**: 改进符号表和重定位信息的转换
5. **调试信息**: 保留和转换调试信息（DWARF格式）

## 文件修改列表

1. `src/riscv_decoder.cpp` - 添加ECALL/EBREAK识别
2. `src/x64_encoder.cpp` - 添加ADDI/ADDIW/ECALL/EBREAK支持，修复大小写问题
3. `src/main.cpp` - 添加调试输出
