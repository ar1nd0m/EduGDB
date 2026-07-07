# EduGDB: A Visual Debugger for a Toy CPU and Cooperative Mini-OS

> **A Project for CSE 3104: Operating System Lab**

---

## Project Information

**Project Title:**  
**EduGDB: A Visual Debugger for a Toy CPU and Cooperative Mini-OS**

**Submitted By**

| Name | Student ID |
|------|------------|
| Arindam Datta | 2201011015 |
| Imtiaz Aziz | 2201011023 |
| Ifteker ibn Illius | 2201011024 |

**Instructor**  
**Md Mynoddin**  
Assistant Professor  
Department of Computer Science and Engineering

**Institution**  
Rangamati Science and Technology University (RMSTU)

**Session:** 2022–2023  
**Submission Date:** 08 July 2026

---

# Overview

EduGDB is an educational operating systems project that demonstrates how a CPU, memory, operating system scheduler, and debugger work together.

Instead of interacting with real hardware, the project simulates an entire computer in software. A custom CPU executes a small instruction set, a cooperative mini operating system schedules multiple tasks, and a debugger allows users to inspect program execution step by step.

The project is designed for students learning:

- Operating Systems
- Computer Architecture
- CPU Design
- Assembly Language
- Debugging Techniques

---

# Features

- Toy CPU emulator
- 64 KB simulated RAM
- 22 custom instructions
- Four general-purpose registers
- Stack support
- Program Counter (PC)
- Status flags
- Cooperative multitasking
- Round-Robin scheduler
- Context switching
- Interactive debugger
- Python-based colorful debugger interface
- Memory inspection
- Register inspection
- Instruction-level execution tracing

---

# Project Architecture

```
                       +--------------------+
                       |      main.c        |
                       +---------+----------+
                                 |
                 +---------------+----------------+
                 |                                |
        +--------v---------+             +--------v--------+
        |      os.c        |             |      cpu.c      |
        | Cooperative OS   |             |    Toy CPU      |
        +--------+---------+             +--------+--------+
                 |                                |
                 +---------------+----------------+
                                 |
                         +-------v-------+
                         |   memory.c    |
                         |   64 KB RAM   |
                         +---------------+

                    External Python Debugger
                              |
                              v
                 debugger/debugger.py
```

---

# Directory Structure

```
EduGDB/
│
├── emulator/
│   ├── cpu.c
│   ├── cpu.h
│   ├── memory.c
│   ├── memory.h
│   ├── os.c
│   ├── os.h
│   └── main.c
│
├── debugger/
│   └── debugger.py
│
├── programs/
│   └── demo.asm
│
├── Makefile
└── README.md
```

---

# Components

## Memory Module

**Files**

```
memory.c
memory.h
```

Implements a 64 KB memory model.

### Functions

- Read 8-bit values
- Read 16-bit values
- Write 8-bit values
- Write 16-bit values
- Load programs into memory
- Dump memory contents

---

## CPU Emulator

**Files**

```
cpu.c
cpu.h
```

Implements a simple processor containing:

- R0
- R1
- R2
- R3
- Program Counter (PC)
- Stack Pointer (SP)
- Status Flags

The CPU repeatedly performs:

```
Fetch
↓

Decode
↓

Execute
↓

Repeat
```

---

## Supported Instructions

| Category | Instructions |
|-----------|-------------|
| Data Movement | MOV, MOVI |
| Arithmetic | ADD, ADDI, SUB, SUBI, MUL |
| Logic | AND, OR, XOR |
| Comparison | CMP |
| Memory | LOAD, STORE |
| Stack | PUSH, POP |
| Branch | JMP, JZ, JNZ, JS |
| System | PRINT |
| Scheduling | YIELD |
| Halt | HLT |

---

## Mini Operating System

**Files**

```
os.c
os.h
```

Implements:

- Task Control Blocks (TCBs)
- Round-Robin scheduling
- Cooperative multitasking
- Context switching
- Instruction quantum

Each task maintains its own:

- Registers
- Stack Pointer
- Program Counter
- Flags
- Execution state

---

## Main Program

**File**

```
main.c
```

Contains three sample programs:

- Task A – Count Up
- Task B – Adder
- Task C – Count Down

It supports two execution modes.

### Normal Mode

Runs all tasks under the scheduler.

### Debug Mode

Runs one task interactively.

---

## Python Debugger

**File**

```
debugger/debugger.py
```

Provides a more readable debugging interface using colored output.

Color scheme:

- 🟢 System calls
- 🟡 Task yield
- 🔴 Task halt
- 🔵 Register dump

---

# Sample Tasks

### Task A

Counts upward and prints values.

```
R0 = 0
R1 = 5

loop:
PRINT R0
R0++
CMP R0,R1
JZ end
YIELD
JMP loop

end:
HLT
```

---

### Task B

Adds numbers and prints results.

---

### Task C

Counts downward until zero.

---

# Building the Project

Compile everything:

```bash
make
```

Clean previous build:

```bash
make clean
```

Rebuild:

```bash
make
```

---

# Running

## Mini-OS Mode

```bash
./edugdb
```

Runs all demo tasks using the scheduler.

---

## Debug Mode

```bash
./edugdb --debug
```

Starts the interactive debugger.

---

## Python Debugger (OS Mode)

```bash
python3 debugger/debugger.py --os
```

---

## Python Debugger (Interactive)

```bash
python3 debugger/debugger.py
```

---

# Debugger Commands

| Command | Description |
|----------|-------------|
| s | Execute one instruction |
| r | Run until YIELD or HLT |
| d | Display registers |
| m 0 | Dump memory from address 0 |
| q | Quit debugger |

---

# Example Execution Flow

```
MOVI R0,0

↓

MOVI R1,5

↓

PRINT R0

↓

ADDI R0,1

↓

CMP R0,R1

↓

JZ END

↓

YIELD

↓

Context Switch

↓

Resume Later

↓

HLT
```

---

# Concepts Demonstrated

- CPU instruction execution
- Fetch–Decode–Execute cycle
- Registers
- RAM
- Stack
- Program Counter
- Status Flags
- Assembly execution
- Bytecode interpretation
- Cooperative multitasking
- Context switching
- Round-Robin scheduling
- Interactive debugging

---

# Learning Objectives

After studying this project, students should understand:

- How CPUs execute instructions
- How machine instructions are decoded
- How memory is accessed
- How stacks operate
- How operating systems schedule tasks
- How context switching works
- How debuggers inspect running programs
- How assembly programs interact with an operating system

---

# Technologies Used

- C (C99)
- Python 3
- GCC
- Make
- Linux Terminal

---

# Future Improvements

- Interrupt handling
- Timer-based preemptive scheduling
- Additional CPU registers
- Call and Return instructions
- Breakpoints
- Watchpoints
- Symbol table support
- Assembly compiler
- Binary executable loader
- Graphical debugger interface

---

# License

This project was developed for academic purposes as part of the **CSE 3104: Operating System Lab** course at **Rangamati Science and Technology University (RMSTU)**.

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
---

# Authors

**Arindam Datta**  
ID: 2201011015

**Imtiaz Aziz**  
ID: 2201011023

**Ifteker ibn Illius**  
ID: 2201011024

Department of Computer Science and Engineering  
Rangamati Science and Technology University (RMSTU)

---

> **EduGDB** demonstrates the fundamental principles of computer architecture, operating systems, and debugging by simulating a complete educational computing environment in software.
