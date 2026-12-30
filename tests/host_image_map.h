#ifndef PSU_HOST_IMAGE_MAP_H
#define PSU_HOST_IMAGE_MAP_H
/* Fixed-address, private writable PE copy; no execution of native code.
 * Windows needs a 64-bit host executable to leave 0x400000 available. */
#ifdef _WIN32
#include <stddef.h>
__declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
__declspec(dllimport) int __stdcall VirtualFree(void*,size_t,unsigned long);
static void* host_image_map(void* base,size_t size){return VirtualAlloc(base,size,0x3000,4);}
static void host_image_unmap(void* base,size_t size){(void)size;VirtualFree(base,0,0x8000);}
#else
#include <sys/mman.h>
static void* host_image_map(void* base,size_t size){
    return mmap(base,size,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
}
static void host_image_unmap(void* base,size_t size){munmap(base,size);}
#endif
#endif
