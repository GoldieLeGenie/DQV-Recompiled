#include "GameServices.hpp"
#include "Compression.hpp"
#include "Archive.hpp"
#include "main/data/FileLoader.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <climits>
#include <deque>
#include <map>
#include <memory>
#include <new>
#include <stdexcept>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace {
struct Allocation {
    std::size_t size, alignment;
    void* heap;
};

struct Heap {
    std::size_t capacity, used = 0;
};

std::map<void*, Allocation>& allocations() {
    static std::map<void*, Allocation> value;
    return value;
}

std::map<void*, std::unique_ptr<Heap>>& heaps() {
    static std::map<void*, std::unique_ptr<Heap>> value;
    return value;
}

// DS heaps live in fixed RAM: a freed block keeps its contents until reused,
// and the game reads some right after freeing them (a monster's palette is
// copied from its texture file after the file is released). Freed blocks stay
// mapped in a bounded queue before returning to the host allocator.
struct Freed {
    void* pointer;
    std::size_t size, alignment;
};

struct Quarantine {
    std::deque<Freed> blocks;
    std::size_t bytes = 0;
};

Quarantine& quarantine() {
    static Quarantine value;
    return value;
}

constexpr std::size_t quarantineLimit = 32 * 1024 * 1024;

void retire(void* p, std::size_t size, std::size_t alignment) {
    auto& q = quarantine();
    q.blocks.push_back({p, size, alignment});
    q.bytes += size;
    while (q.bytes > quarantineLimit && q.blocks.size() > 1) {
        const auto oldest = q.blocks.front();
        q.blocks.pop_front();
        q.bytes -= oldest.size;
        ::operator delete(oldest.pointer, std::align_val_t(oldest.alignment));
    }
}

void drainQuarantine() {
    auto& q = quarantine();
    for (const auto& block : q.blocks) {
        ::operator delete(block.pointer, std::align_val_t(block.alignment));
    }
    q.blocks.clear();
    q.bytes = 0;
}

const pc::Assets* mounted = nullptr;

Heap& getHeap(void* p) {
    auto it = heaps().find(p);
    if (it == heaps().end()) {
        throw std::runtime_error("Uninitialized game heap");
    }
    return *it->second;
}

void* makeHeap(std::size_t capacity) {
    auto heap = std::make_unique<Heap>();
    heap->capacity = capacity;
    auto pointer = heap.get();
    heaps().emplace(pointer, std::move(heap));
    return pointer;
}

constexpr std::size_t readSlack = 0x400;

void* allocate(void* heap, int size, int alignment) {
    if (size < 0 || alignment == INT_MIN) {
        throw std::runtime_error("Invalid allocation size/alignment");
    }
    auto align = static_cast<std::size_t>(alignment < 0 ? -alignment : alignment);
    if (align == 0 || (align & (align - 1))) {
        throw std::runtime_error("Alignment must be a power of two");
    }
    align = std::max(align, alignof(std::max_align_t));
    const auto n = std::max<std::size_t>(size, 1);
    auto& h = getHeap(heap);
    if (n > h.capacity - h.used) {
        throw std::bad_alloc();
    }
    // The DS rounds texture sizes up to 1 KB and palettes to 32 bytes when it
    // copies them to VRAM, reading past the end of the file into the next heap
    // block: every block gets a zeroed tail the game may read.
    void* p = ::operator new(n + readSlack, std::align_val_t(align));
    std::memset(static_cast<unsigned char*>(p) + n, 0, readSlack);
    try {
        allocations().emplace(p, Allocation{n, align, heap});
    } catch (...) {
        ::operator delete(p, std::align_val_t(align));
        throw;
    }
    h.used += n;
    return p;
}

void release(void* heap, void* p) {
    if (!p) {
        return;
    }
    auto it = allocations().find(p);
    if (it == allocations().end() || it->second.heap != heap) {
        throw std::runtime_error("Invalid game heap free");
    }
    auto a = it->second;
    getHeap(heap).used -= a.size;
    allocations().erase(it);
    retire(p, a.size, a.alignment);
}

struct AllocatorFunctions {
    void* (*alloc)(NNSFndAllocator*, unsigned int);
    void (*free)(NNSFndAllocator*, void*);
};

void* allocatorAlloc(NNSFndAllocator* allocator, unsigned int size) {
    if (size > INT_MAX) {
        throw std::bad_alloc();
    }
    return allocate(allocator->pHeap, static_cast<int>(size), static_cast<int>(allocator->heapParam1));
}

void allocatorFree(NNSFndAllocator* allocator, void* pointer) {
    release(allocator->pHeap, pointer);
}

AllocatorFunctions hostAllocatorFunctions{allocatorAlloc, allocatorFree};

void initAllocator(NNSFndAllocator* allocator, void* heap, int alignment) {
    *allocator = {&hostAllocatorFunctions, heap, static_cast<unsigned int>(alignment), 0};
}

const pc::Assets& assets() {
    if (!mounted) {
        throw std::runtime_error("Game filesystem not mounted");
    }
    return *mounted;
}

std::vector<std::uint8_t> read(const char* name) {
    if (!assets().contains(name)) {
        return {};
    }
    auto data = assets().read(name);
    if (data.size() > INT_MAX) {
        throw std::runtime_error("Asset too large for game API");
    }
    return data;
}
} // namespace

MainHeap g_MainHeap{};

TouchPanel::TouchPanel() : calibrationData_{}, touch_(0), x_(0), y_(0), trigger_(0), release_(0), oldTouch_(0) {}

TouchPanel g_TouchPanel;
void* g_uncompressBuffers[2]{};
dss::File dss::g_File{};

namespace pc {
void printStack();
}

namespace {
// The journal keeps where the game asked for it.
[[noreturn]] void missingResource(const char* name) {
    std::fprintf(stderr, "Game resource missing: %s\n", name);
    pc::printStack();
    throw std::runtime_error(std::string("Game resource missing: ") + name);
}
} // namespace

namespace pc {
GameServices::GameServices(const Assets& files) {
    if (mounted) {
        throw std::runtime_error("Game services already running");
    }
    mounted = &files;
    try {
        initHeap(&g_MainHeap, 0x18000, 0x1000, 64 * 1024 * 1024, 0);
        dss::g_File.init(0);
    } catch (...) {
        heaps().clear();
        mounted = nullptr;
        throw;
    }
}

GameServices::~GameServices() {
    for (const auto& [p, a] : allocations()) {
        ::operator delete(p, std::align_val_t(a.alignment));
    }
    drainQuarantine();
    allocations().clear();
    heaps().clear();
    g_MainHeap = {};
    g_uncompressBuffers[0] = g_uncompressBuffers[1] = nullptr;
    mounted = nullptr;
}

std::size_t liveGameAllocations() {
    return allocations().size();
}

bool isGameTextPointer(std::uintptr_t value) {
    // The original menu API encodes either a string pointer or a message ID
    // in an integer and recognizes pointers by the DS RAM address range.
    // Host stacks/static data are often below that range. Check ownership
    // without dereferencing arbitrary message IDs as addresses.
    if (!value) {
        return false;
    }
    auto it = allocations().upper_bound(reinterpret_cast<void*>(value));
    if (it != allocations().begin()) {
        --it;
        const auto start = reinterpret_cast<std::uintptr_t>(it->first);
        if (value >= start && value - start < it->second.size) {
            return true;
        }
    }
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(reinterpret_cast<void*>(value), &info, sizeof(info)) || info.State != MEM_COMMIT ||
        (info.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
        !(info.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY))) {
        return false;
    }
    ULONG_PTR low = 0, high = 0;
    GetCurrentThreadStackLimits(&low, &high);
    // Reserved stack space can overlap numeric message IDs in a Win32 process.
    // Only committed bytes in active caller frames can hold a supplied string.
    if (value >= std::max<std::uintptr_t>(low, reinterpret_cast<std::uintptr_t>(&info)) && value < high) {
        return true;
    }
    return info.Type == MEM_IMAGE && info.AllocationBase == GetModuleHandleW(nullptr);
}

std::size_t gameBytesAfter(const void* pointer) {
    const auto value = reinterpret_cast<std::uintptr_t>(pointer);
    auto it = allocations().upper_bound(const_cast<void*>(pointer));
    if (it == allocations().begin()) {
        return 0;
    }
    --it;
    const auto start = reinterpret_cast<std::uintptr_t>(it->first);
    return value >= start && value - start < it->second.size ? it->second.size - (value - start) : 0;
}

std::span<const std::uint8_t> gameAllocation(const void* pointer) {
    const auto address = reinterpret_cast<std::uintptr_t>(pointer);
    for (const auto& [p, a] : allocations()) {
        const auto begin = reinterpret_cast<std::uintptr_t>(p);
        if (address >= begin && address - begin < a.size) {
            return {static_cast<const std::uint8_t*>(pointer), a.size - (address - begin)};
        }
    }
    throw std::runtime_error("Resource pointer is outside a game allocation");
}
} // namespace pc

void initHeap(MainHeap* h, unsigned int s0, unsigned int s1, unsigned int s2, int) {
    if (h->heap0_ || h->heap1_ || h->heap2_) {
        throw std::runtime_error("Game heaps already initialized");
    }
    h->heap0_ = makeHeap(s0);
    h->heap1_ = makeHeap(s1);
    h->heap2_ = makeHeap(s2);
    h->size0_ = s0;
    h->size1_ = s1;
    h->size2_ = s2;
    h->free0_ = s0;
    h->free1_ = s1;
    h->free2_ = s2;
    initAllocator(&h->allocator0_, h->heap0_, 32);
    initAllocator(&h->allocator1_, h->heap1_, 32);
    initAllocator(&h->allocator2_, h->heap2_, 32);
}

extern "C" int pcTryInitAllocator(void* allocator, void* heap, int alignment) {
    if (!heaps().contains(heap)) {
        return 0;
    }
    initAllocator(static_cast<NNSFndAllocator*>(allocator), heap, alignment);
    return 1;
}

void* allocAppHeap(MainHeap* h, int n, int a) {
    return allocate(h->heap2_, n, a);
}

void* dssAlloc(MainHeap* h, int n, int a) {
    return allocate(h->heap2_, n, a);
}

void freeSystemHeap(MainHeap* h, void* p) {
    release(h->heap1_, p);
}

void freeAppHeap(MainHeap* h, void* p) {
    release(h->heap2_, p);
}

void dssFree(MainHeap* h, void* p) {
    release(h->heap2_, p);
}

unsigned int getHeap0FreeSize(MainHeap* h) {
    auto& v = getHeap(h->heap0_);
    return static_cast<unsigned int>(v.capacity - v.used);
}

unsigned int getSystemHeapFreeSize(MainHeap* h) {
    auto& v = getHeap(h->heap1_);
    return static_cast<unsigned int>(v.capacity - v.used);
}

unsigned int getAppHeapFreeSize(MainHeap* h) {
    auto& v = getHeap(h->heap2_);
    return static_cast<unsigned int>(v.capacity - v.used);
}

unsigned int getAppHeapTotalFreeSize(MainHeap* h) {
    return getAppHeapFreeSize(h);
}

void** getHeap0(MainHeap* h) {
    return &h->heap0_;
}

void** getSystemHeap(MainHeap* h) {
    return &h->heap1_;
}

void** getAppHeap(MainHeap* h) {
    return &h->heap2_;
}

// Marks the blocks allocated so far (heap debugging on the DS): nothing to do here.
void markHeapBlocks(MainHeap*) {}

int roundUp(int value, int alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

void freeSystemMemory(void* p) {
    freeSystemHeap(&g_MainHeap, p);
}

void setCompressedData(void* src) {
    g_uncompressBuffers[0] = src;
}

unsigned int getUncompressedSize(void* src) {
    auto bytes = pc::gameAllocation(src ? src : g_uncompressBuffers[0]);
    if (bytes.size() < 4) {
        throw std::runtime_error("Compression header truncated");
    }
    return bytes[1] | (unsigned(bytes[2]) << 8) | (unsigned(bytes[3]) << 16);
}

int isCompressed(void* src) {
    return pc::isCompressed(pc::gameAllocation(src));
}

void uncompressData(void* dst) {
    auto decoded = pc::decompress(pc::gameAllocation(g_uncompressBuffers[0]));
    if (pc::gameAllocation(dst).size() < decoded.size()) {
        throw std::runtime_error("Decompression destination too small");
    }
    std::memcpy(dst, decoded.data(), decoded.size());
    g_uncompressBuffers[1] = dst;
}

void* uncompressAlloc(void* src) {
    auto decoded = pc::decompress(pc::gameAllocation(src));
    auto* p = dssAlloc(&g_MainHeap, static_cast<int>(decoded.size()), 4);
    std::memcpy(p, decoded.data(), decoded.size());
    return p;
}

namespace {
void decompressSdk(const void* src, void* dst, unsigned format) {
    const auto input = pc::gameAllocation(src);
    if (input.empty() || (input[0] & 0xf0) != format) {
        throw std::runtime_error("Wrong SDK decompression format");
    }
    const auto decoded = pc::decompress(input);
    if (!dst && !decoded.empty()) {
        throw std::runtime_error("Null decompression destination");
    }
    // Like the original SDK entry points, the caller provides output capacity.
    if (!decoded.empty()) {
        std::memcpy(dst, decoded.data(), decoded.size());
    }
}
} // namespace

extern "C" void func_02070620(const void* src, void* dst) {
    decompressSdk(src, dst, 0x10);
}

extern "C" void func_02070720(const void* src, void* dst) {
    decompressSdk(src, dst, 0x20);
}

extern "C" void func_02070818(const void* src, void* dst) {
    decompressSdk(src, dst, 0x30);
}

unsigned int roundDown(unsigned int n, unsigned int a) {
    return n & ~(a - 1);
}

void dss::File::init(int) {
    loadFsTable();
    readOffset_ = readSize_ = size_ = 0;
}

void dss::File::loadFsTable() {
    assets();
}

int dss::File::loadToBuffer(const char* name, void* dst, int) {
    int result = readRomFile(name, dst);
    readOffset_ = 0;
    return result;
}

int dss::File::loadPartToBuffer(const char* name, void* dst, int offset, int size, int a) {
    readOffset_ = offset;
    readSize_ = size;
    return loadToBuffer(name, dst, a);
}

int dss::File::loadFileNormal(const char* n, void* p) {
    return readRomFile(n, p);
}

int dss::File::loadFileSwitching(const char* n, void* p) {
    return readRomFile(n, p);
}

void* dss::File::allocAndLoad(const char* name, int tail, LoadSwitch) {
    if (!assets().contains(name)) {
        // The DS gives an empty block for a missing file (size 0, nothing
        // read): the monster book sets up monster 0, which has no files.
        std::fprintf(stderr, "Game resource missing: %s (empty block, as on the DS)\n", name);
        size_ = 0;
        return dssAlloc(&g_MainHeap, 0, tail ? -32 : 32);
    }
    size_ = getRomFileSize(name);
    void* p = dssAlloc(&g_MainHeap, size_, tail ? -32 : 32);
    try {
        loadToBuffer(name, p, 0);
    } catch (...) {
        dssFree(&g_MainHeap, p);
        throw;
    }
    return p;
}

void* dss::File::loadCompressed(const char* name, LoadSwitch) {
    return readCompressedFile(name);
}

int dss::File::getFileSize(const char* n, LoadSwitch) {
    return getRomFileSize(n);
}

bool dss::File::isExist(const char* n, LoadSwitch sw) {
    return getFileSize(n, sw) != 0;
}

int dss::File::getRomFileSize(const char* n) {
    return static_cast<int>(read(n).size());
}

int dss::File::readRomFile(const char* name, void* dst) {
    auto bytes = read(name);
    if (readOffset_ < 0 || readSize_ < 0) {
        throw std::runtime_error("Negative game file range");
    }
    const auto offset = std::min<std::size_t>(readOffset_, bytes.size());
    auto count = bytes.size() - offset;
    if (readSize_) {
        count = std::min<std::size_t>(count, readSize_);
        readSize_ = 0;
    }
    if (count) {
        if (!dst) {
            throw std::runtime_error("Null game file destination");
        }
        std::memcpy(dst, bytes.data() + offset, count);
    }
    size_ = static_cast<int>(count);
    return size_;
}

// An LZ-compressed file, uncompressed into a new block of the application heap.
void* dss::File::readCompressedFile(const char* name) {
    if (!assets().contains(name)) {
        missingResource(name);
    }
    const auto bytes = read(name);
    const auto decoded = pc::decompress(bytes);
    size_ = static_cast<int>(decoded.size());
    void* p = dssAlloc(&g_MainHeap, size_, 0x20);
    if (!decoded.empty()) {
        std::memcpy(p, decoded.data(), decoded.size());
    }
    return p;
}

// NitroSystem expanded-heap calls the game makes on its own heaps (fnd_expheap.c).
extern "C" int pcIsNativeHeap(const void* heap) {
    return heaps().contains(const_cast<void*>(heap));
}

// Shrinking a block in place (FldStage keeps a model file's textures and frees the rest).
extern "C" std::uint32_t pcResizeNativeBlock(void* heap, void* block, std::uint32_t size) {
    auto it = allocations().find(block);
    if (it == allocations().end() || it->second.heap != heap) {
        throw std::runtime_error("Invalid game heap resize");
    }
    size = (size + 3) & ~3u;
    if (size > it->second.size) {
        return 0;
    }
    getHeap(heap).used -= it->second.size - size;
    it->second.size = size;
    return size;
}

extern "C" std::uint32_t pcNativeHeapUsed(void* heap) {
    return static_cast<std::uint32_t>(getHeap(heap).used);
}

extern "C" std::uint32_t pcNativeHeapFree(void* heap) {
    auto& h = getHeap(heap);
    return static_cast<std::uint32_t>(h.capacity - h.used);
}
