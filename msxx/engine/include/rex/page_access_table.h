// What may be done with each page of the game's memory, remembered by those who change it (src/core/memory_posix.cpp). Linux can only
// tell by a text file (/proc/self/maps), and the question comes at every write to memory that the graphics side watches, inside the
// handler of the fault. One byte for each 4 KB, in blocks for 4 GB of addresses, made only where Cover asks for them.
// Get never allocates or waits. Whoever changes pages must keep others out from before the system's call until after Set.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace rex::memory {

class PageAccessTable {
 public:
  static constexpr unsigned kPageBits = 12, kBlockBits = 32;
  static constexpr size_t kPageSize = size_t(1) << kPageBits;
  static constexpr size_t kPagesInBlock = size_t(1) << (kBlockBits - kPageBits);
  static constexpr size_t kBlocks = size_t(1) << 15;  // (a program has 47 bits of addresses)
  static constexpr int kUnknown = -1;
  using Page = std::atomic<uint8_t>;  // 0: unknown, otherwise 1 + access
  static_assert(sizeof(Page) == 1 && Page::is_always_lock_free);

  // From now on this range is kept. make gives kPagesInBlock zero bytes, or null: then it stays unknown.
  void Cover(uintptr_t at, size_t length, void* (*make)(size_t bytes)) {
    if (!length || at + (length - 1) < at) return;
    for (uintptr_t b = at >> kBlockBits; b <= (at + (length - 1)) >> kBlockBits && b < kBlocks; ++b) {
      if (!blocks_[b].load(std::memory_order_acquire)) {
        blocks_[b].store(static_cast<Page*>(make(kPagesInBlock)), std::memory_order_release);
      }
    }
  }
  // Every page that holds a part of the range
  void Set(uintptr_t at, size_t length, int access) { Fill(at, length, uint8_t(access + 1)); }
  void Forget(uintptr_t at, size_t length) { Fill(at, length, 0); }

  int Get(uintptr_t at) const {
    const size_t b = at >> kBlockBits;
    const Page* pages = b < kBlocks ? blocks_[b].load(std::memory_order_acquire) : nullptr;
    return pages ? int(pages[(at >> kPageBits) & (kPagesInBlock - 1)].load(std::memory_order_relaxed)) - 1 : kUnknown;
  }
  bool Knows(uintptr_t at, size_t length) const {
    if (!length || at + (length - 1) < at) return false;
    for (uintptr_t p = at >> kPageBits; p <= (at + (length - 1)) >> kPageBits; ++p) {
      if (Get(p << kPageBits) == kUnknown) return false;
    }
    return true;
  }

 private:
  void Fill(uintptr_t at, size_t length, uint8_t value) {
    if (!length || at + (length - 1) < at) return;
    const uintptr_t last = (at + (length - 1)) >> kPageBits;
    for (uintptr_t p = at >> kPageBits; p <= last;) {
      const size_t b = p >> (kBlockBits - kPageBits);
      if (b >= kBlocks) return;
      const uintptr_t next = uintptr_t(b + 1) << (kBlockBits - kPageBits);
      Page* pages = blocks_[b].load(std::memory_order_acquire);
      if (!pages) {
        p = next;
        continue;
      }
      for (; p <= last && p < next; ++p) pages[p & (kPagesInBlock - 1)].store(value, std::memory_order_relaxed);
    }
  }
  std::atomic<Page*> blocks_[kBlocks]{};
};

}  // namespace rex::memory
