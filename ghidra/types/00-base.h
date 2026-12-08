/*
 * PhysicsWorks base types. Parsed first (files in ghidra/types/ are parsed in name order),
 * so every TYPES-<X>.h can use these. Keep everything here plain C that Ghidra's C parser
 * accepts: no #include, no #define, no templates.
 *
 * Target: stormworks64.exe, x86-64 Windows, MSVC 2019. Pointers are 8 bytes, long is 4.
 */

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef long long int64_t;
typedef unsigned long long uint64_t;
typedef unsigned long long uintptr_t;
typedef long long intptr_t;

/* MSVC std::string (x64, release): 32 bytes, small-string buffer of 16. */
typedef struct pw_msvc_string {
    union {
        char buf[16];   /* 0x00 inline storage when capacity < 16 */
        char *ptr;      /* 0x00 heap pointer otherwise */
    } data;
    uint64_t size;      /* 0x10 */
    uint64_t capacity;  /* 0x18 */
} pw_msvc_string;

/* MSVC std::vector<T> (x64): three pointers, element type unknown here. */
typedef struct pw_msvc_vector {
    void *first;        /* 0x00 begin */
    void *last;         /* 0x08 end */
    void *end;          /* 0x10 end of capacity */
} pw_msvc_vector;
