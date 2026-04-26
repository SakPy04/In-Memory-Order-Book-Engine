#pragma once
#include <cstdint>
#include <cstring>
#include <algorithm>

class CacheOptimization {
public:
    static constexpr size_t L1_CACHE_LINE = 64;
    static constexpr size_t L2_CACHE_SIZE = 256 * 1024;

    template<typename T>
    static void prefetch(const T* ptr, int distance = 0) {
        if (!ptr) return;
        __builtin_prefetch(ptr + distance, 0, 3);
    }

    template<typename T>
    static T* align_alloc(size_t count) {
        size_t alignment = L1_CACHE_LINE;
        void* ptr = nullptr;
        if (posix_memalign(&ptr, alignment, count * sizeof(T))) {
            return nullptr;
        }
        return static_cast<T*>(ptr);
    }

    static void align_free(void* ptr) {
        if (ptr) free(ptr);
    }

    struct AlignedBuffer {
        static constexpr size_t ALIGNMENT = 64;
        char* data;
        size_t capacity;
        size_t size;

        AlignedBuffer(size_t cap) : capacity(cap), size(0) {
            data = CacheOptimization::align_alloc<char>(cap);
        }

        ~AlignedBuffer() {
            if (data) CacheOptimization::align_free(data);
        }

        void write(const void* src, size_t len) {
            if (size + len > capacity) return;
            std::memcpy(data + size, src, len);
            size += len;
        }

        void reset() {
            size = 0;
        }

        void* get_aligned_ptr(size_t offset = 0) {
            return data + offset;
        }
    };

    static void flush_cache_line(void* ptr) {
        __builtin_ia32_clflush(ptr);
    }

    static void memory_barrier() {
        __sync_synchronize();
    }

    struct CompactOrder {
        uint32_t id_hash;
        uint16_t flags;
        uint16_t status_side_type;
        uint32_t price_bits;
        uint32_t qty;
        uint32_t filled;
        uint64_t ts;

        void from_components(uint64_t id, uint64_t qty, uint32_t qty_filled, 
                            double price, bool is_buy, bool is_limit) {
            id_hash = static_cast<uint32_t>(id ^ (id >> 32));
            qty = qty;
            filled = qty_filled;
            ts = 0;
            status_side_type = (is_buy ? 1 : 0) | (is_limit ? 2 : 0);
            std::memcpy(&price_bits, &price, sizeof(uint32_t));
        }
    } __attribute__((packed));

    static_assert(sizeof(CompactOrder) <= 32, "CompactOrder should fit in cache line");
};

class CacheAwareList {
public:
    struct Node {
        uint64_t order_id;
        uint64_t qty;
        uint32_t next_idx;
        uint32_t prev_idx;
        uint32_t filled;
        uint32_t _pad;
    } __attribute__((aligned(64)));

    static constexpr uint32_t INVALID_IDX = UINT32_MAX;
    static constexpr size_t MAX_NODES = 65536;

    Node nodes[MAX_NODES];
    uint32_t head, tail, size;

    CacheAwareList() : head(INVALID_IDX), tail(INVALID_IDX), size(0) {
        std::memset(nodes, 0, sizeof(nodes));
    }

    void push_back(uint64_t order_id, uint64_t qty) {
        if (size >= MAX_NODES) return;
        
        uint32_t new_idx = size++;
        nodes[new_idx].order_id = order_id;
        nodes[new_idx].qty = qty;
        nodes[new_idx].filled = 0;
        nodes[new_idx].next_idx = INVALID_IDX;
        nodes[new_idx].prev_idx = tail;

        if (tail != INVALID_IDX) {
            nodes[tail].next_idx = new_idx;
        }
        if (head == INVALID_IDX) {
            head = new_idx;
        }
        tail = new_idx;
    }

    void pop_front() {
        if (head == INVALID_IDX) return;
        
        uint32_t old_head = head;
        head = nodes[head].next_idx;
        
        if (head == INVALID_IDX) {
            tail = INVALID_IDX;
        } else {
            nodes[head].prev_idx = INVALID_IDX;
        }
    }

    uint64_t front_order_id() const {
        return head == INVALID_IDX ? 0 : nodes[head].order_id;
    }

    uint64_t front_remaining() const {
        if (head == INVALID_IDX) return 0;
        return nodes[head].qty - nodes[head].filled;
    }

    void fill_front(uint64_t amount) {
        if (head == INVALID_IDX) return;
        nodes[head].filled = std::min(nodes[head].qty, nodes[head].filled + amount);
    }

    bool empty() const {
        return head == INVALID_IDX;
    }
};
