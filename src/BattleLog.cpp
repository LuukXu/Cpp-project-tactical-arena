#include "BattleLog.h"
#include <iostream>

void BattleLog::addEntry(const std::string& entry) {
    if (!entry.empty()) {
        entries.push_back(entry);
    }
}

void BattleLog::printFullLog() const {
    std::cout << "\n--- Battle Log (" << entries.size() << " acties) ---\n";
    for (std::size_t i = 0; i < entries.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << entries[i] << "\n";
    }
}

const std::vector<std::string>& BattleLog::getEntries() const {
    return entries;
}

std::size_t BattleLog::size() const {
    return entries.size();
}

void BattleLog::clear() {
    entries.clear();
}