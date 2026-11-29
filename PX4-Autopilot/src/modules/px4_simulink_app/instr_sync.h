/* Copyright 2026 The MathWorks, Inc. */

/* Provides simple atomic pointer and flag operations for thread/interrupt safety in MDF logging.
Ensures proper memory ordering using GCC built-ins for multi-threaded access.
Used to safely share pointers and flags between threads in MDF code. */

#ifndef INSTR_SYNC
#define INSTR_SYNC

/* =========================
Atomic Pointer Operations
========================= */
#define INSTR_ATOMIC_PTR_DEFINE(ptr)                void * ptr
#define INSTR_ATOMIC_PTR_INIT(ptr, val)             ptr = val
#define INSTR_ATOMIC_PTR_WRITE_RELEASE(ptr, val)    \
do {                        \
__sync_synchronize();   \
ptr = (val);            \
} while(0)
#define INSTR_ATOMIC_PTR_READ_ACQUIRE(res, ptr)     \
do {                        \
res = ptr;              \
__sync_synchronize();   \
} while(0)

/* =========================
Atomic Flag Operations
========================= */
#define INSTR_ATOMIC_FLAG_DEFINE(flag) char flag
#define INSTR_ATOMIC_FLAG_INIT(flag) flag = 0
#define INSTR_ATOMIC_FLAG_SET(flag)    \
do {                        \
__sync_synchronize();   \
flag = 1;               \
__sync_synchronize();   \
} while(0)
#define INSTR_ATOMIC_FLAG_GET(res, flag)     \
do {                        \
__sync_synchronize();   \
res = flag;             \
__sync_synchronize();   \
} while(0)

#endif /* INSTR_SYNC */
