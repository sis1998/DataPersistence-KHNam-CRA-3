#include "Repository.h"
#include "../vendor/json.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

using json = nlohmann::json;

Repository::Repository(const std::string& filePath)
    : filePath_(filePath), nextId_(1)
{
    load();
}

void Repository::load()
{
    std::ifstream f(filePath_);
    if (!f.is_open())
        return;

    try {
        json arr = json::parse(f);
        for (const auto& item : arr) {
            Record r;
            r.id    = item.at("id").get<int>();
            r.name  = item.at("name").get<std::string>();
            r.value = item.at("value").get<std::string>();
            store_[r.id] = r;
            nextId_ = std::max(nextId_, r.id + 1);
        }
    }
    catch (const std::exception& e) {
        std::cerr << "[Repository] JSON 파싱 오류: " << e.what()
                  << " — 빈 저장소로 시작합니다.\n";
        store_.clear();
        nextId_ = 1;
    }
}

void Repository::flush() const
{
    json arr = json::array();
    for (const auto& [id, r] : store_)
        arr.push_back({ {"id", r.id}, {"name", r.name}, {"value", r.value} });

    std::ofstream f(filePath_);
    if (!f.is_open())
        throw std::runtime_error("파일을 열 수 없습니다: " + filePath_);

    f << arr.dump(2) << '\n';
}

Record Repository::create(const std::string& name, const std::string& value)
{
    Record r{ nextId_++, name, value };
    store_[r.id] = r;
    flush();
    return r;
}

std::vector<Record> Repository::readAll() const
{
    std::vector<Record> result;
    result.reserve(store_.size());
    for (const auto& [id, r] : store_)
        result.push_back(r);
    return result;
}

std::optional<Record> Repository::readById(int id) const
{
    auto it = store_.find(id);
    if (it == store_.end())
        return std::nullopt;
    return it->second;
}

bool Repository::update(int id, const std::string& name, const std::string& value)
{
    auto it = store_.find(id);
    if (it == store_.end())
        return false;
    it->second.name  = name;
    it->second.value = value;
    flush();
    return true;
}

bool Repository::remove(int id)
{
    if (store_.erase(id) == 0)
        return false;
    flush();
    return true;
}
