/* Standalone regression for the real compiler blob diagnostic path.
   Run with AddressSanitizer to catch reads beyond non-NUL blobs. */
#include <assert.h>

/* Always-on host test check. Unlike assert, this is never compiled out,
   and evaluates its expression exactly once. */
#ifndef PSU_HOST_CHECK_DEFINED
#define PSU_HOST_CHECK_DEFINED
#include <stdio.h>
#include <stdlib.h>
#define HOST_CHECK(expr) ((expr) ? (void)0 : (fprintf(stderr, "%s:%d: HOST_CHECK failed: %s\n", __FILE__, __LINE__, #expr), abort(), (void)0))
#endif
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef uint32_t u32;
typedef void* (*GBPointer)(void*);
typedef u32 (*GU0)(void*);
typedef struct
{
    void** vtable;
    const char* data;
    u32 size;
} Blob;
#define GM(o, n, T) ((T)((Blob*)(o))->vtable[n])
static void* get_pointer(void* o)
{
    return (void*)((Blob*)o)->data;
}
static u32 get_size(void* o)
{
    return ((Blob*)o)->size;
}
static char result[800];
static unsigned calls;
static void g_emit(char* line, char* end)
{
    HOST_CHECK(end >= line && end - line <= 797);
    *end++ = '\r';
    *end++ = '\n';
    *end = 0;
    memcpy(result, line, (size_t)(end - line + 1));
    ++calls;
}
#include "../modules/compiler_diagnostic.h"

int main(void)
{
    void* vtable[5] = {0, 0, 0, (void*)get_pointer, (void*)get_size};
    Blob blob = {vtable, 0, 0};
    gp_compiler_diagnostic(0, "prefix: ");
    HOST_CHECK(calls == 0);

    char* small = malloc(3);
    HOST_CHECK(small);
    memcpy(small, "bad", 3); /* deliberately no NUL */
    blob.data = small;
    blob.size = 3;
    gp_compiler_diagnostic(&blob, "prefix: ");
    HOST_CHECK(strcmp(result, "prefix: bad\r\n") == 0);
    free(small);

    blob.data = (const char*)1; /* zero size must not dereference data */
    blob.size = 0;
    gp_compiler_diagnostic(&blob, "prefix: ");
    HOST_CHECK(strcmp(result, "prefix: \r\n") == 0);
    blob.data = 0;
    blob.size = 9;
    gp_compiler_diagnostic(&blob, "prefix: ");
    HOST_CHECK(strcmp(result, "prefix: \r\n") == 0);

    blob.data = "a\0b";
    blob.size = 3;
    gp_compiler_diagnostic(&blob, "prefix: ");
    HOST_CHECK(strcmp(result, "prefix: a\r\n") == 0);

    char long_message[1000], long_prefix[1000];
    memset(long_message, 'm', sizeof(long_message));
    memset(long_prefix, 'p', sizeof(long_prefix));
    long_prefix[999] = 0;
    blob.data = long_message;
    blob.size = sizeof(long_message);
    gp_compiler_diagnostic(&blob, "prefix: ");
    HOST_CHECK(strlen(result) == 8 + 700 + 2);
    HOST_CHECK(strcmp(result + 708, "\r\n") == 0);
    gp_compiler_diagnostic(&blob, long_prefix);
    HOST_CHECK(strlen(result) == 799 && strcmp(result + 797, "\r\n") == 0);
    HOST_CHECK(calls == 6);
    puts("Compiler diagnostic: six sized-blob and capacity checks PASS");
    return 0;
}
