// Standalone check of the dx11 compressed-DDJ payload cache: keys, LRU eviction, size limits,
// budget accounting and concurrent access. Not part of the client. From a shell with the VS build
// tools (toolchain\env.cmd), in this folder:
//   cl /nologo /EHsc DDJPayloadCacheTest.cpp ..\..\DDJPayloadCache.cpp
#include "../../DDJPayloadCache.h"
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include <string>
#include <vector>

static int g_failures = 0;

#define CHECK(condition) \
    do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); ++g_failures; } } while (0)

static IFileManager* FakeFM(int index)
{
    return reinterpret_cast<IFileManager*>(static_cast<ULONG_PTR>(0x1000 + index));
}

static void CheckBasic()
{
    CDDJPayloadCache cache(1024 * 1024, 64 * 1024);
    IFileManager* fm = FakeFM(0);
    const BYTE data[] = { 1, 2, 3, 4, 5 };
    BYTE out[8] = { 0 };
    size_t size = 0;

    CHECK(!cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(cache.GetStats().misses == 1);

    cache.Insert(fm, "a\\b.ddj", 0, data, sizeof(data));
    CDDJPayloadCache::Stats stats = cache.GetStats();
    CHECK(stats.entries == 1);
    CHECK(stats.inserts == 1);
    CHECK(stats.committedBytes >= sizeof(data));
    CHECK(stats.committedBytes <= stats.budgetBytes);

    CHECK(cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(data));
    CHECK(memcmp(out, data, sizeof(data)) == 0);
    CHECK(cache.GetStats().hits == 1);

    // File manager, path and offset are all part of the key.
    CHECK(!cache.Copy(FakeFM(1), "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(!cache.Copy(fm, "a\\c.ddj", 0, out, sizeof(out), &size));
    CHECK(!cache.Copy(fm, "a\\b.ddj", 12, out, sizeof(out), &size));

    // The same path at another offset is a separate entry with its own bytes.
    const BYTE offsetData[] = { 6, 7, 8 };
    cache.Insert(fm, "a\\b.ddj", 12, offsetData, sizeof(offsetData));
    size = 0;
    CHECK(cache.Copy(fm, "a\\b.ddj", 12, out, sizeof(out), &size));
    CHECK(size == sizeof(offsetData) && memcmp(out, offsetData, sizeof(offsetData)) == 0);
    CHECK(cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(data) && memcmp(out, data, sizeof(data)) == 0);
    CHECK(cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), NULL));

    // A destination buffer that is too small is a miss and leaves the entry usable.
    size = 99;
    CHECK(!cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(data) - 1, &size));
    CHECK(size == 0);
    size = 0;
    CHECK(cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(data) && memcmp(out, data, sizeof(data)) == 0);

    // Replacing a key keeps the committed byte count bounded, and the entry owns its copy.
    const BYTE replaced[] = { 9, 8, 7 };
    BYTE mutableData[] = { 9, 8, 7 };
    cache.Insert(fm, "a\\b.ddj", 0, mutableData, sizeof(mutableData));
    mutableData[0] = 0xEE;
    size = 0;
    CHECK(cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(replaced) && memcmp(out, replaced, sizeof(replaced)) == 0);
    out[0] = 0xDD;
    CHECK(cache.Copy(fm, "a\\b.ddj", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(replaced) && memcmp(out, replaced, sizeof(replaced)) == 0);
    CHECK(cache.Copy(fm, "a\\b.ddj", 12, out, sizeof(out), &size));
    CHECK(size == sizeof(offsetData) && memcmp(out, offsetData, sizeof(offsetData)) == 0);
    stats = cache.GetStats();
    CHECK(stats.entries == 2);
    CHECK(stats.committedBytes <= stats.budgetBytes);
    CHECK(stats.committedBytes > 0 && stats.committedBytes < 128);

    // Invalid payloads are not inserted.
    cache.Insert(fm, "bad", 0, NULL, 5);
    cache.Insert(fm, "bad", 0, data, 0);
    cache.Insert(NULL, "bad", 0, data, sizeof(data));
    cache.Insert(fm, NULL, 0, data, sizeof(data));
    CHECK(!cache.Copy(fm, "bad", 0, out, sizeof(out), &size));
    CHECK(cache.GetStats().entries == 2);
}

static void CheckLargePayload()
{
    CDDJPayloadCache cache(512 * 1024, 256 * 1024);
    IFileManager* fm = FakeFM(5);
    const size_t nSize = 64 * 1024 + 17;
    std::vector<BYTE> payload(nSize);
    for (size_t i = 0; i < payload.size(); ++i)
        payload[i] = static_cast<BYTE>(i * 11 + 5);

    cache.Insert(fm, "big\\payload.ddj", 0, payload.data(), payload.size());
    CDDJPayloadCache::Stats stats = cache.GetStats();
    CHECK(stats.entries == 1);
    CHECK(stats.inserts == 1);
    CHECK(stats.committedBytes >= payload.size());
    CHECK(stats.committedBytes <= stats.budgetBytes);

    std::vector<BYTE> out(nSize);
    size_t got = 0;
    CHECK(cache.Copy(fm, "big\\payload.ddj", 0, out.data(), out.size(), &got));
    CHECK(got == payload.size() && memcmp(out.data(), payload.data(), payload.size()) == 0);

    // The budget counts the committed allocation block, so holding one byte less evicts it.
    cache.SetBudgetBytes(stats.committedBytes - 1);
    stats = cache.GetStats();
    CHECK(stats.entries == 0);
    CHECK(stats.committedBytes == 0);
}

static void CheckLru()
{
    CDDJPayloadCache cache(1024 * 1024, 1000);
    IFileManager* fm = FakeFM(2);
    BYTE payload[400];
    for (size_t i = 0; i < sizeof(payload); ++i)
        payload[i] = static_cast<BYTE>(i * 7 + 3);
    BYTE out[400];
    size_t size = 0;

    cache.Insert(fm, "a", 0, payload, sizeof(payload));
    const size_t one = cache.GetStats().committedBytes;
    CHECK(one >= sizeof(payload));
    cache.SetBudgetBytes(one * 2);

    cache.Insert(fm, "b", 0, payload, sizeof(payload));
    CHECK(cache.GetStats().entries == 2);
    CHECK(cache.GetStats().committedBytes <= cache.BudgetBytes());

    // Touching a makes b the least recently used entry.
    CHECK(cache.Copy(fm, "a", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(payload));

    cache.Insert(fm, "c", 0, payload, sizeof(payload));
    CDDJPayloadCache::Stats stats = cache.GetStats();
    CHECK(stats.entries == 2);
    CHECK(stats.evictions == 1);
    CHECK(stats.committedBytes <= stats.budgetBytes);
    CHECK(!cache.Copy(fm, "b", 0, out, sizeof(out), &size));
    CHECK(cache.Copy(fm, "a", 0, out, sizeof(out), &size));
    CHECK(cache.Copy(fm, "c", 0, out, sizeof(out), &size));

    // An entry over the per-entry cap is rejected without evicting cached entries.
    std::vector<BYTE> big(cache.MaxEntryBytes() + 1, 0xEE);
    cache.Insert(fm, "big", 0, big.data(), big.size());
    stats = cache.GetStats();
    CHECK(stats.entries == 2);
    CHECK(stats.evictions == 1);
    CHECK(stats.rejected == 1);
    CHECK(!cache.Copy(fm, "big", 0, out, sizeof(out), &size));
    CHECK(cache.Copy(fm, "a", 0, out, sizeof(out), &size));
    CHECK(cache.Copy(fm, "c", 0, out, sizeof(out), &size));

    // Shrinking the budget evicts the least recently used entry (a).
    cache.SetBudgetBytes(one);
    stats = cache.GetStats();
    CHECK(stats.entries == 1);
    CHECK(stats.committedBytes <= stats.budgetBytes);
    CHECK(!cache.Copy(fm, "a", 0, out, sizeof(out), &size));
    CHECK(cache.Copy(fm, "c", 0, out, sizeof(out), &size));

    cache.Clear();
    stats = cache.GetStats();
    CHECK(stats.entries == 0);
    CHECK(stats.committedBytes == 0);
    CHECK(stats.hits == 0 && stats.misses == 0 && stats.inserts == 0 && stats.evictions == 0);
}

static void CheckRejectBudget()
{
    CDDJPayloadCache cache(64 * 1024, 4096);
    IFileManager* fm = FakeFM(3);
    BYTE keep[128];
    for (size_t i = 0; i < sizeof(keep); ++i)
        keep[i] = static_cast<BYTE>(i);
    cache.Insert(fm, "keep", 0, keep, sizeof(keep));
    const size_t committed = cache.GetStats().committedBytes;
    CHECK(committed > 0);
    cache.SetBudgetBytes(committed);

    std::vector<BYTE> tooBig(cache.BudgetBytes() + 32, 0x5A);
    cache.Insert(fm, "tooBig", 0, tooBig.data(), tooBig.size());
    CDDJPayloadCache::Stats stats = cache.GetStats();
    CHECK(stats.entries == 1);
    CHECK(stats.rejected == 1);
    CHECK(stats.committedBytes == committed);

    BYTE out[128];
    size_t size = 0;
    CHECK(cache.Copy(fm, "keep", 0, out, sizeof(out), &size));
    CHECK(size == sizeof(keep));
    CHECK(memcmp(out, keep, sizeof(keep)) == 0);
    CHECK(!cache.Copy(fm, "tooBig", 0, out, sizeof(out), &size));

    // A zero budget rejects everything and drops the resident entries.
    cache.SetBudgetBytes(0);
    stats = cache.GetStats();
    CHECK(stats.entries == 0);
    CHECK(stats.committedBytes == 0);
    cache.Insert(fm, "zero", 0, keep, sizeof(keep));
    CHECK(cache.GetStats().entries == 0);
    CHECK(!cache.Copy(fm, "keep", 0, out, sizeof(out), &size));
}

struct ThreadArgs
{
    CDDJPayloadCache* cache;
    unsigned threadId;
    volatile LONG* errors;
};

static DWORD WINAPI CacheThreadProc(LPVOID param)
{
    ThreadArgs* args = static_cast<ThreadArgs*>(param);
    IFileManager* fm = FakeFM(4);
    BYTE out[256];
    for (unsigned iter = 0; iter < 2500; ++iter)
    {
        const unsigned keyIndex = (iter * 5 + args->threadId * 3) % 17;
        const DWORD offset = (keyIndex % 3 == 0) ? 12 : 0;
        const size_t size = 48 + (keyIndex % 4) * 32;
        const BYTE seed = static_cast<BYTE>(keyIndex * 13 + (offset ? 7 : 0) + 1);
        char path[32];
        sprintf_s(path, "key\\t%u.ddj", keyIndex);
        std::vector<BYTE> payload(size);
        for (size_t i = 0; i < size; ++i)
            payload[i] = static_cast<BYTE>(seed + i * 3);

        if ((iter + args->threadId) % 3 == 0)
        {
            args->cache->Insert(fm, path, offset, payload.data(), payload.size());
        }
        else
        {
            size_t got = 0;
            if (args->cache->Copy(fm, path, offset, out, sizeof(out), &got))
            {
                if (got != size || memcmp(out, payload.data(), size) != 0)
                    InterlockedIncrement(args->errors);
            }
        }
    }
    return 0;
}

static void CheckThreads()
{
    CDDJPayloadCache cache(16 * 1024, 1024);
    volatile LONG errors = 0;
    enum { kThreads = 4 };
    HANDLE threads[kThreads];
    ThreadArgs args[kThreads];
    for (unsigned i = 0; i < kThreads; ++i)
    {
        args[i].cache = &cache;
        args[i].threadId = i;
        args[i].errors = &errors;
        threads[i] = CreateThread(NULL, 0, CacheThreadProc, &args[i], 0, NULL);
        CHECK(threads[i] != NULL);
    }
    if (WaitForMultipleObjects(kThreads, threads, TRUE, 30000) != WAIT_OBJECT_0)
        CHECK(false);
    for (unsigned i = 0; i < kThreads; ++i)
        if (threads[i])
            CloseHandle(threads[i]);
    CHECK(errors == 0);
    CDDJPayloadCache::Stats stats = cache.GetStats();
    CHECK(stats.committedBytes <= stats.budgetBytes);
    CHECK(stats.entries <= 17);
}

int main()
{
    CheckBasic();
    CheckLargePayload();
    CheckLru();
    CheckRejectBudget();
    CheckThreads();
    if (g_failures)
    {
        printf("DDJPayloadCacheTest: %d failure(s)\n", g_failures);
        return 1;
    }
    printf("DDJPayloadCacheTest: all checks passed\n");
    return 0;
}
