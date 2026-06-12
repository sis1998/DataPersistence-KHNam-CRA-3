#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "Model.h"

class Repository {
public:
    explicit Repository(const std::string& filePath);

    Record                  create(const std::string& name, const std::string& value);
    std::vector<Record>     readAll() const;
    std::optional<Record>   readById(int id) const;
    bool                    update(int id, const std::string& name, const std::string& value);
    bool                    remove(int id);

private:
    std::string                         filePath_;
    std::unordered_map<int, Record>     store_;
    int                                 nextId_;

    void load();
    void flush() const;
};
