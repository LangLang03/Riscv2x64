#!/bin/bash

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEST_DIR="$SCRIPT_DIR/test_elfs"
mkdir -p "$TEST_DIR"

create_simple_test() {
    cat > /tmp/simple_test.s << 'EOF'
.section .text
.globl _start
_start:
    li a0, 0
    li a7, 93
    ecall
EOF
    
    if command -v riscv64-unknown-elf-as &> /dev/null; then
        riscv64-unknown-elf-as -o /tmp/simple_test.o /tmp/simple_test.s
        riscv64-unknown-elf-ld -o "$TEST_DIR/simple_test.elf" /tmp/simple_test.o
        echo "Created simple_test.elf"
    else
        echo "Warning: riscv64-unknown-elf-as not found, skipping RISC-V ELF generation"
    fi
}

create_arithmetic_test() {
    cat > /tmp/arithmetic_test.s << 'EOF'
.section .text
.globl _start
_start:
    li a0, 10
    li a1, 20
    add a2, a0, a1
    sub a3, a1, a0
    li a7, 93
    li a0, 0
    ecall
EOF
    
    if command -v riscv64-unknown-elf-as &> /dev/null; then
        riscv64-unknown-elf-as -o /tmp/arithmetic_test.o /tmp/arithmetic_test.s
        riscv64-unknown-elf-ld -o "$TEST_DIR/arithmetic_test.elf" /tmp/arithmetic_test.o
        echo "Created arithmetic_test.elf"
    fi
}

create_memory_test() {
    cat > /tmp/memory_test.s << 'EOF'
.section .data
value: .quad 42

.section .text
.globl _start
_start:
    la a0, value
    ld a1, 0(a0)
    sd a1, 8(a0)
    li a7, 93
    li a0, 0
    ecall
EOF
    
    if command -v riscv64-unknown-elf-as &> /dev/null; then
        riscv64-unknown-elf-as -o /tmp/memory_test.o /tmp/memory_test.s
        riscv64-unknown-elf-ld -o "$TEST_DIR/memory_test.elf" /tmp/memory_test.o
        echo "Created memory_test.elf"
    fi
}

create_branch_test() {
    cat > /tmp/branch_test.s << 'EOF'
.section .text
.globl _start
_start:
    li a0, 10
    li a1, 20
    beq a0, a1, equal
    bne a0, a1, not_equal
equal:
    li a2, 1
    j end
not_equal:
    li a2, 2
end:
    li a7, 93
    li a0, 0
    ecall
EOF
    
    if command -v riscv64-unknown-elf-as &> /dev/null; then
        riscv64-unknown-elf-as -o /tmp/branch_test.o /tmp/branch_test.s
        riscv64-unknown-elf-ld -o "$TEST_DIR/branch_test.elf" /tmp/branch_test.o
        echo "Created branch_test.elf"
    fi
}

create_function_test() {
    cat > /tmp/function_test.s << 'EOF'
.section .text
.globl _start
_start:
    li a0, 5
    call double_value
    mv a1, a0
    li a7, 93
    li a0, 0
    ecall

double_value:
    addi a0, a0, 1
    add a0, a0, a0
    ret
EOF
    
    if command -v riscv64-unknown-elf-as &> /dev/null; then
        riscv64-unknown-elf-as -o /tmp/function_test.o /tmp/function_test.s
        riscv64-unknown-elf-ld -o "$TEST_DIR/function_test.elf" /tmp/function_test.o
        echo "Created function_test.elf"
    fi
}

echo "Creating test RISC-V ELF files..."
create_simple_test
create_arithmetic_test
create_memory_test
create_branch_test
create_function_test

rm -f /tmp/*.s /tmp/*.o

echo "Test ELF files created in $TEST_DIR"
ls -la "$TEST_DIR" 2>/dev/null || echo "No ELF files created (RISC-V toolchain not available)"
