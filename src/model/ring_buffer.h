/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cassert>
#include <cstddef>
#include <vector>

// Fixed-capacity circular buffer. Used by the waterfall widget to keep the
// most recent rows: once full, `push` overwrites the oldest element. Indexing
// is by age, `at(0)` is the oldest retained element and `at(size()-1)` the
// newest, so a renderer can walk oldest->newest without wrapping.
namespace model {

template <typename T>
class RingBuffer {
  public:
    explicit RingBuffer(std::size_t capacity) : storage_(capacity), capacity_(capacity) {
        assert(capacity > 0 && "RingBuffer capacity must be >= 1");
    }

    // Append `value`, discarding the oldest element when full.
    void push(const T& value) {
        const std::size_t write = (start_ + count_) % capacity_;
        storage_[write] = value;
        if (count_ < capacity_) {
            ++count_;
        } else {
            start_ = (start_ + 1) % capacity_;
        }
    }

    std::size_t size() const { return count_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return count_ == 0; }
    bool full() const { return count_ == capacity_; }

    void clear() {
        start_ = 0;
        count_ = 0;
    }

    // Element `index` ages from the oldest (0) to the newest (size()-1).
    const T& at(std::size_t index) const {
        assert(index < count_ && "RingBuffer::at out of range");
        return storage_[(start_ + index) % capacity_];
    }

    const T& oldest() const { return at(0); }
    const T& newest() const { return at(count_ - 1); }

  private:
    std::vector<T> storage_;
    std::size_t capacity_;
    std::size_t start_ = 0; // index of the oldest element
    std::size_t count_ = 0;
};

} // namespace model