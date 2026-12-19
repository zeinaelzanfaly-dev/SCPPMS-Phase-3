#ifndef I_REPOSITORY_H
#define I_REPOSITORY_H

#include <optional>
#include <string>
#include <vector>

// The one storage interface every controller talks to (Dependency Inversion).
// Controllers only see IRepository<T>&; main.cpp and the tests decide whether
// the real object behind it is a CsvRepository or an InMemoryRepository.
//
// T must provide:  std::string getId() const,
//                  std::string toCsv() const,
//                  static T fromCsv(const std::string& line)
template <typename T>
class IRepository {
public:
    virtual ~IRepository() = default;

    // Stores a new item. If an item with the same id already exists,
    // nothing changes (check with findById first if you need to know).
    virtual void add(const T& item) = 0;

    // The item with this id, or std::nullopt if there is none.
    virtual std::optional<T> findById(const std::string& id) const = 0;

    // Every stored item, in the order they were added. Empty if none.
    virtual std::vector<T> getAll() const = 0;

    // Replaces the item that has the same id. false = no such item.
    virtual bool update(const T& item) = 0;

    // Deletes the item with this id. false = no such item.
    virtual bool remove(const std::string& id) = 0;
};

#endif
