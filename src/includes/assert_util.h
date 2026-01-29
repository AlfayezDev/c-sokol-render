#pragma once
#include <stdio.h>
#include <assert.h>
#include <stdarg.h>

// Custom assert macro with error logging
#define ASSERT_LOG(condition, format, ...) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "Assertion failed: %s\n", #condition); \
            fprintf(stderr, "File: %s, Line: %d\n", __FILE__, __LINE__); \
            fprintf(stderr, format "\n", ##__VA_ARGS__); \
            assert(condition); \
        } \
    } while (0)


