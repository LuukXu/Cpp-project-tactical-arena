#ifndef BATTLE_LOG_H
#define BATTLE_LOG_H

#include <cstddef>
#include <string>
#include <vector>

class BattleLog {
private:
    std::vector<std::string> entries;

public:
    void addEntry(const std::string& entry);
    void printFullLog() const;
    const std::vector<std::string>& getEntries() const;
    std::size_t size() const;
    void clear();
};

#endif // BATTLE_LOG_H