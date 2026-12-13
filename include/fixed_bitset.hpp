#pragma once
#include <cstdint>
#include <cstddef>
#include <bit>
#include <vector>
#include <cassert>

// A fixed-size bitset backed by 64-bit words, exposing word-level access
// so callers can use hardware bit-scan instructions instead of checking
// one bit at a time. std::bitset doesn't expose its internal words, which
// is why we need our own version here.
class FixedBitset {
public:
    explicit FixedBitset(size_t num_bits)
        : num_bits_(num_bits),
          words_((num_bits + 63) / 64, 0ULL) {}  // round up to whole words

    void set(size_t i) {
        assert(i < num_bits_);
        words_[i / 64] |= (1ULL << (i % 64));
    }

    void clear(size_t i) {
        assert(i < num_bits_);
        words_[i / 64] &= ~(1ULL << (i % 64));
    }

    bool test(size_t i) const {
        assert(i < num_bits_);
        return (words_[i / 64] >> (i % 64)) & 1ULL;
    }

    // Finds the lowest set bit at index >= from. Returns num_bits_ if none found.
    size_t find_next_set(size_t from) const {
        if (from >= num_bits_) return num_bits_;

        size_t word_idx = from / 64;
        size_t bit_offset = from % 64;

        // Check the starting word, masking off bits below 'from'.
        uint64_t word = words_[word_idx] & (~0ULL << bit_offset);
        if (word != 0) {
            return word_idx * 64 + std::countr_zero(word);
        }

        // Scan subsequent words, skipping whole empty words in one step.
        for (size_t w = word_idx + 1; w < words_.size(); ++w) {
            if (words_[w] != 0) {
                return w * 64 + std::countr_zero(words_[w]);
            }
        }
        return num_bits_;  // nothing found
    }

    // Finds the highest set bit at index <= from. Returns SIZE_MAX if none found.
    size_t find_prev_set(size_t from) const {
        if (from >= num_bits_) from = num_bits_ - 1;

        size_t word_idx = from / 64;
        size_t bit_offset = from % 64;

        // Mask off bits above 'from' within the starting word.
        // bit_offset+1 bits are valid (0..bit_offset), so shift width is 64-(bit_offset+1).
        uint64_t mask = (bit_offset == 63) ? ~0ULL : ((1ULL << (bit_offset + 1)) - 1);
        uint64_t word = words_[word_idx] & mask;
        if (word != 0) {
            return word_idx * 64 + (63 - std::countl_zero(word));
        }

        // Scan earlier words, going backward.
        for (size_t w = word_idx; w-- > 0; ) {
            if (words_[w] != 0) {
                return w * 64 + (63 - std::countl_zero(words_[w]));
            }
        }
        return static_cast<size_t>(-1);  // sentinel: nothing found
    }

private:
    size_t num_bits_;
    std::vector<uint64_t> words_;
};
