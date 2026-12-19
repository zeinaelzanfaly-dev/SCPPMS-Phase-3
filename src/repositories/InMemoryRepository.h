#ifndef IN_MEMORY_REPOSITORY_H
#define IN_MEMORY_REPOSITORY_H

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "repositories/IRepository.h"

// Keeps everything in a plain vector. Used by the tests so they never touch
// the disk. A vector (not a map) keeps items in the order they were added,
// which is also the order CsvRepository will write them to the file, and the
// data sets here are tiny, so a simple linear search is fine.
template <typename T>
class InMemoryRepository : public IRepository<T> {
public:
    void add(const T& item) override {
        if (indexOf(item.getId()) != NOT_FOUND) {
            return;  // ids are unique: keep the existing item untouched
        }
        items_.push_back(item);
    }

    std::optional<T> findById(const std::string& id) const override {
        std::size_t index = indexOf(id);
        if (index == NOT_FOUND) {
            return std::nullopt;
        }
        return items_[index];
    }

    std::vector<T> getAll() const override {
        return items_;
    }

    bool update(const T& item) override {
        std::size_t index = indexOf(item.getId());
        if (index == NOT_FOUND) {
            return false;
        }
        items_[index] = item;
        return true;
    }

    bool remove(const std::string& id) override {
        std::size_t index = indexOf(id);
        if (index == NOT_FOUND) {
            return false;
        }
        items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }

private:
    static constexpr std::size_t NOT_FOUND = static_cast<std::size_t>(-1);

    std::size_t indexOf(const std::string& id) const {
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].getId() == id) {
                return i;
            }
        }
        return NOT_FOUND;
    }

    std::vector<T> items_;
};

#endif
