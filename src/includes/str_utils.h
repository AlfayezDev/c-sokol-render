#pragma once
#include <stdio.h>
#include <string.h>
#include "assert_util.h"
#define MAX_STRING_LENGTH 1024
void log_message(const char *message) {
  printf("[LOG]: %s\n", message);
  fflush(stdout);
}
// Cross-platform safe string copy
#if defined(_MSC_VER) && (_MSC_VER >= 1400) // Visual Studio 2005 or later
    #define SAFE_STRCPY(dest, destsize, src) strcpy_s(dest, destsize, src)
#else
    #define SAFE_STRCPY(dest, destsize, src) do { \
        ASSERT_LOG(dest != NULL, "Destination string is NULL"); \
        ASSERT_LOG(src != NULL, "Source string is NULL"); \
        ASSERT_LOG(destsize > 0, "Destination size is 0"); \
        strncpy(dest, src, destsize - 1); \
        dest[destsize - 1] = '\0'; \
    } while(0)
#endif

// Function to merge two strings into a provided buffer
const char* merge_strings(const char* prefix, const char* postfix) {
    static char result[2][MAX_STRING_LENGTH];
    static int buffer_index = 0;
    static const char* error_message = "Error: Unable to merge strings";
    char* current_buffer;

    // Check for NULL inputs
    if (prefix == NULL || postfix == NULL) {
        fprintf(stderr, "Error: NULL input to merge_strings\n");
        return error_message;
    }

    // Choose the current buffer (simple round-robin for thread safety)
    current_buffer = result[buffer_index];
    buffer_index = (buffer_index + 1) % 2;

    size_t prefix_len = strlen(prefix);
    size_t postfix_len = strlen(postfix);

    // Check if the combined length exceeds the buffer size
    if (prefix_len + postfix_len >= MAX_STRING_LENGTH) {
        fprintf(stderr, "Error: Combined string length (%zu + %zu) exceeds buffer size (%d)\n", 
                prefix_len, postfix_len, MAX_STRING_LENGTH);
        return error_message;
    }

    // Perform the merge
    snprintf(current_buffer, MAX_STRING_LENGTH, "%s%s", prefix, postfix);

    return current_buffer;
}
