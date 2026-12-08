// Worker I recovered layouts (offsets observed in disassembly; sizes are minimums).
// Prefix i_ = worker-I area, to avoid collisions with base types.

// Sync block used by c_application_state_game::update_thread_task (0x1408496c0),
// where rbx = this + 0xa0. Same +0x10-lock/+0x50-CV arrangement is assumed by
// thread_task_queue_push waiters; verify before relying on CV offset elsewhere.
typedef struct i_mutex_cv_block {
    // +0x00 mutex (STL-style): owner tid at +0x48, recursion count at +0x4c,
    //                 ops-table ptr at +0x08 (unlock fn at ops+0x18). Lock 0x14095e8d0, unlock 0x14095e8f4.
    uint8_t _mutex[0x50];       // +0x00 .. +0x4f (observed fields within)
    // +0x50 condition variable: wait 0x14095ec38 (rcx=cv, rdx=mutex), signal 0x14095ebc4 (rcx=cv)
    uint8_t _cv[0x48];          // +0x50 .. +0x97 (size inferred from next field)
    uint32_t _gen_notified;     // +0x98 incremented under lock, then CV signalled (0x140849780)
    uint32_t _gen_snapshot;     // +0x9c waiter copies/notifies pattern: mov edi,[rbx+0x9c]; inc; store (0x14084970b)
} i_mutex_cv_block;

// Ring-buffer task queue passed as rcx to thread_task_queue_push (0x14017d580).
typedef struct i_thread_task_queue {
    uint8_t _pad0[0x18];
    void **ring_buf;            // +0x18 array of task pointers (grown by 0x1408e2260)
    uint32_t ring_cap;          // +0x20
    uint32_t ring_head;         // +0x24 (next write slot = (head + count) % cap, computed at push)
    uint32_t ring_count;        // +0x28
    uint8_t _pad2c[0xc];        // +0x2c .. +0x37
    // +0x38 mutex (locked at push via 0x14095e8d0 on queue+0x38); CV signalled at +0x90
    // via 0x14095ebc4 after enqueue. (mutex+0x50 == condvar+0x88-ish gap unverified; +0x90
    // is the exact address passed to the wake call at 0x14017d631.)
    uint8_t _sync[0x68];        // +0x38 .. +0x9f (contains mutex at +0x38 and CV at +0x90)
} i_thread_task_queue;

// Flagged object tested by locked_flag_test (0x14017d0a0): lock at +0x10, flag at +8.
// Also the object at [this+0xce190]+0x4e0 in 0x14084c850's Sleep(1) poll.
typedef struct i_locked_flag_obj {
    uint64_t _pad0;             // +0x00
    int32_t flag;               // +0x08 tested under lock at +0x10
    // +0x10 mutex (same STL-style block as above, passed to 0x14095e8d0/0x14095e8f4)
    uint8_t _mutex[0x50];       // +0x10 .. +0x5f (minimum)
} i_locked_flag_obj;
