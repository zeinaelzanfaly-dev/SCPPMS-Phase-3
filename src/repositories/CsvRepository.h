#ifndef CSV_REPOSITORY_H
#define CSV_REPOSITORY_H

#include <fstream>
#include <optional>
#include <string>
#include <vector>

#include "repositories/InMemoryRepository.h"
#include "repositories/IRepository.h"
#include "util/Text.h"

// Keeps its items in a CSV file, one line per item (the app uses this one).
// It loads the file once when it is created, then rewrites the file after
// every change. Inside it is an InMemoryRepository, so the rules for add,
// find, update and remove are exactly the same as in the tests.
//
// Safe by design (project input safety rule):
//   - a missing file simply means "no items yet"
//   - blank lines and damaged lines are skipped (fromCsv gives an item whose
//     getId() is "" for a damaged line)
//   - if the file cannot be written (for example the folder does not exist)
//     the program keeps working with the data in memory and nothing crashes
//
// T needs: getId(), toCsv(), static fromCsv(line), and to be copyable.
template <typename T>
class CsvRepository : public IRepository<T> {
public:
    explicit CsvRepository(const std::string& filePath) : filePath_(filePath) {
        load();
    }

    void add(const T& item) override {
        if (item.getId().empty()) {
            return;  // not a real item, never store it
        }
        if (memory_.findById(item.getId()).has_value()) {
            return;  // ids are unique, keep the existing one
        }
        memory_.add(item);
        save();
    }

    std::optional<T> findById(const std::string& id) const override {
        return memory_.findById(id);
    }

    std::vector<T> getAll() const override {
        return memory_.getAll();
    }

    bool update(const T& item) override {
        if (!memory_.update(item)) {
            return false;
        }
        save();
        return true;
    }

    bool remove(const std::string& id) override {
        if (!memory_.remove(id)) {
            return false;
        }
        save();
        return true;
    }

private:
    void load() {
        std::ifstream file(filePath_);
        if (!file.is_open()) {
            return;  // no file yet
        }
        std::string line;
        while (std::getline(file, line)) {
            if (isBlank(line)) {
                continue;
            }
            T item = T::fromCsv(line);
            if (item.getId().empty()) {
                continue;  // damaged line, skip it
            }
            memory_.add(item);
        }
    }

    void save() const {
        std::ofstream file(filePath_, std::ios::trunc);
        if (!file.is_open()) {
            return;  // cannot write: keep going with the data in memory
        }
        for (const T& item : memory_.getAll()) {
            file << item.toCsv() << '\n';
        }
    }

    std::string filePath_;
    InMemoryRepository<T> memory_;
};

#endif
