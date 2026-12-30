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
#include <stdio.h>
#include <string.h>
typedef uint32_t u32;
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define WORLD_DIALOGUE 1
#define OWNER_SCOPE 1
#define __fastcall
#include "registry.inc"
static u32 creation_project, creation_owner;
static struct
{
    u32 wrapper, project, w, h;
    float x, y;
} levelup_pending;
static u32 native_calls, expected_key, expected_edx, checks;
static void ck(int b)
{
    HOST_CHECK(b);
    checks++;
}
static void original(u32 key, u32 edx)
{
    ck(key == expected_key && edx == expected_edx);
    ck(!find_project(key));
    ck(creation_project != key && levelup_pending.project != key);
    native_calls++;
}
#define PSU_CSD_PROJECT_DESTRUCT original
#include "adapter.inc"
static void retire(u32 key)
{
    expected_key = key;
    expected_edx = 0x12345678;
    hook_project_destroy(key, expected_edx);
}
static void reset(void)
{
    memset(projects, 0, sizeof projects);
    memset(project_buckets, 0, sizeof project_buckets);
    memset(project_links, 0, sizeof project_links);
    project_count = project_free = 0;
}
static void dirty(Project* p)
{
    p->owner = 11;
    p->selectable = 2;
    p->vtable = 13;
    p->cursor = 14;
    p->dialogue_arrow = 1;
    p->levelup_valid = 1;
    p->choice_w = 3840;
}
static void clean(u32 key, u32 flags, u32 logical, u32 site)
{
    Project* p = find_project(key);
    ck(p && p->project == key && p->flags == flags && p->logical == logical && p->update_site == site);
    ck(!p->owner && !p->selectable && !p->vtable && !p->cursor && !p->dialogue_arrow && !p->levelup_valid &&
       !p->choice_w);
}
static void audit(u32 live)
{
    u32 seen[COUNT(projects)] = {0}, n = 0, free_count = 0;
    for (u32 b = 0; b < COUNT(project_buckets); b++)
        for (u32 link = project_buckets[b]; link; link = project_links[link - 1])
        {
            ck(link <= project_count);
            ck(!seen[link - 1]++);
            ck(projects[link - 1].project && project_bucket(projects[link - 1].project) == b);
            ck(find_project(projects[link - 1].project) == &projects[link - 1]);
            n++;
        }
    for (u32 link = project_free; link; link = project_links[link - 1])
    {
        ck(link <= project_count);
        ck(!seen[link - 1]++);
        ck(!projects[link - 1].project && !projects[link - 1].owner && !projects[link - 1].selectable &&
           !projects[link - 1].cursor);
        free_count++;
    }
    ck(n == live && n + free_count == project_count);
}
int main(void)
{
    ck(!find_project(0));
    remember_project(0, 1, 1, 1);
    forget_project(0);
    ck(!project_count);
    /* Fill to live capacity, then retire and replace every slot repeatedly. */
    for (u32 i = 0; i < COUNT(projects); i++)
    {
        u32 k = 0x10000000 + 64 * i;
        remember_project(k, i, 0, 9);
        clean(k, i, 0, 9);
        dirty(find_project(k));
    }
    audit(1024);
    remember_project(0x70000000, 0, 0, 0);
    ck(!find_project(0x70000000));
    for (u32 round = 0; round < 128; round++)
    {
        for (u32 j = 0; j < 1024; j++)
        {
            u32 i = (j * 373) & 1023, k = 0x10000000 + 0x10000 * round + 64 * i, newkey = k + 0x10000;
            Project* old = find_project(k);
            ck(old != 0);
            creation_project = k;
            creation_owner = 1;
            levelup_pending.project = k;
            levelup_pending.wrapper = 2;
            retire(k);
            ck(!creation_owner && !levelup_pending.wrapper);
            remember_project(newkey, round, 1, 7);
            ck(find_project(newkey) == old);
            clean(newkey, round, 1, 7);
            dirty(old);
        }
        audit(1024);
    }
    /* Reused native address, repeated update, unknown destructor. */
    u32 k = 0x10800000;
    Project* p = find_project(k);
    ck(p != 0);
    remember_project(k, 99, 0, 8);
    ck(find_project(k) == p);
    clean(k, 99, 0, 8);
    dirty(p);
    retire(k);
    remember_project(k, 3, 0, 4);
    clean(k, 3, 0, 4);
    creation_project = 17;
    levelup_pending.project = 19;
    retire(0x77777777);
    ck(creation_project == 17 && levelup_pending.project == 19);
    audit(1024);
    /* Force one bucket chain: remove head, middle and tail, then reuse. */
    reset();
    u32 keys[64], n = 0;
    for (u32 v = 4; n < 64; v += 4)
        if (project_bucket(v) == 0)
        {
            keys[n++] = v;
            remember_project(v, 1, 0, 2);
        }
    audit(64);
    retire(keys[63]);
    retire(keys[31]);
    retire(keys[0]);
    audit(61);
    for (u32 i = 0; i < 64; i++)
        ck((find_project(keys[i]) != 0) == (i != 63 && i != 31 && i != 0));
    for (u32 i = 0; i < 64; i++)
        forget_project(keys[i]);
    audit(0);
    ck(project_count == 64);
    for (u32 i = 0; i < 64; i++)
        remember_project(keys[i], 2, 1, 3);
    audit(64);
    printf("PASS: %u checks, %u native destructor forwards, 131072 lifetime replacements\n", checks, native_calls);
}
