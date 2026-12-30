/* Supplied PSUC.exe (newer Clementine revision) only. Staging adapter; runtime admission is deliberately separate.
 * targets: create, begin, end, present, reset, release (existing stdcall hooks).
 * Requires shared match/stage_patch/encode_u32, u8/u32 and COUNT.
 */
static const struct { u32 va; const char *bytes; u32 size; } clementine_render_guards[] = {
#define G(va, bytes) {va, bytes, sizeof(bytes)-1}
    G(0x7765dc, "\x6a\x20\xe8\x81\x6f\x09\x00\x3b\xc6\xa3\xc0\x88\xa8\x00\x75\x37"),
    G(0x80d564, "\xff\x25\x40\xd4\x86\x00"),
    G(0x775349, "\x8b\x15\x3c\x91\xa8\x00\xa1\xc0\x88\xa8\x00\x8b\x08\x68\x30\x91\xa8\x00\x68\xc8\x88\xa8\x00\x53\x52\x8b\x15\xc4\x88\xa8\x00\x56"),
    G(0x775369, "\x52\x50\xff\x51\x40\x85\xc0"),
    G(0x775394, "\xa1\x30\x91\xa8\x00\x8b\x08\x8d\x54\x24\x0c\x52\x50\xff\x51\x1c"),
    G(0x7753a4, "\xa1\x30\x91\xa8\x00\x8b\x08\x50\xff\x51\x08\xc7\x05\x30\x91\xa8\x00\x00\x00\x00\x00"),
    G(0x7753c4, "\x68\x30\x91\xa8\x00\xf6\xd2\x68\xc8\x88\xa8\x00\x0f\xb6\xc2\x8b\x15\x3c\x91\xa8\x00\x53\x52"),
    G(0x7753db, "\x8b\x15\xc4\x88\xa8\x00\x83\xe0\xf8\xc1\xe0\x1c\x56\xa3\xfc\x88\xa8\x00\xa1\xc0\x88\xa8\x00"),
    G(0x7753f9, "\x85\xc0\x0f\x8c\x71\xff\xff\xff"),
    G(0x785300, "\xa1\x30\x91\xa8\x00\x8b\x08\x50"),
    G(0x78530e, "\xc3"),
    G(0x785310, "\xa1\x30\x91\xa8\x00\x8b\x08\x50"),
    G(0x78531e, "\xa1\x30\x91\xa8\x00"),
    G(0x785331, "\x8a\x15\xc8\x91\xa8\x00\xb1\x01\x84\xd1\x74\x2e\x8a\x15\x10\xdc\xa8\x00\x84\xd2\x75\x24\x85\xc0\x74\x20"),
    G(0x78534b, "\x8b\x15\x44\x91\xa8\x00\xa1\x30\x91\xa8\x00\x52\x88\x0d\x10\xdc\xa8\x00"),
    G(0x785363, "\x6a\x02\xe8\x76\x19\xff\xff\x59\xc3"),
    G(0x775c90, "\xa1\x30\x91\xa8\x00\x85\xc0\x74\x10"),
    G(0x775c9f, "\xc7\x05\x30\x91\xa8\x00\x00\x00\x00\x00"),
#undef G
};
static const struct {u32 va; const char *original, *prefix; u32 size, prefix_size;} clementine_render_sites[] = {
#define S(va, original, prefix) {va, original, prefix, sizeof(original)-1, sizeof(prefix)-1}
    S(0x7753f2, "\x8b\x08\x52\x50\xff\x51\x40", "\x52\x50"),
    S(0x785308, "\xff\x91\xa4\x00\x00\x00", ""),
    S(0x785318, "\xff\x91\xa8\x00\x00\x00", ""),
    S(0x785323, "\x8b\x10\x6a\x00\x6a\x00\x6a\x00\x6a\x00\x50\xff\x52\x44", "\x6a\x00\x6a\x00\x6a\x00\x6a\x00\x50"),
    S(0x78535d, "\x8b\x08\x50\xff\x51\x40", "\x50"),
    S(0x775c99, "\x8b\x08\x50\xff\x51\x08", "\x50"),
#undef S
};
static int prepare_clementine_render(const u32 targets[6]) {
    u32 i,j;
    /* Validate every original span before staging any of the six writes. */
    for(i=0;i<COUNT(clementine_render_guards);i++)
        if(!match(clementine_render_guards[i].va,(const u8*)clementine_render_guards[i].bytes,clementine_render_guards[i].size))return -1;
    for(i=0;i<COUNT(clementine_render_sites);i++)
        if(!targets[i]||!match(clementine_render_sites[i].va,(const u8*)clementine_render_sites[i].original,clementine_render_sites[i].size))return -1;
    for(i=0;i<COUNT(clementine_render_sites);i++){
        u8 bytes[32];
        u32 va=clementine_render_sites[i].va,n=clementine_render_sites[i].size,p=clementine_render_sites[i].prefix_size;
        if(n>COUNT(bytes)||p+5>n)return -1;
        for(j=0;j<n;j++)((volatile u8*)bytes)[j]=j<p?(u8)clementine_render_sites[i].prefix[j]:0x90;
        bytes[p]=0xe8;encode_u32(bytes+p+1,targets[i]-va-p-5);
        if(!stage_patch(va,bytes,n))return -1;
    }
    return 1;
}
