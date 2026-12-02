#include "HashTable.h"

double HashTable::MAX_LOAD = 0.7;

HashTable::HashTable(size_t initialSize) {
    if (initialSize < 11) initialSize = 11;
    table.assign(initialSize, Line());
}

// Why: multiplying by 31 before adding each character makes the hash
// depend on letter order, so words with the same letters get different
// slots. Digits like 3 and 7 are just characters, so they work too.
// "% m" at each step keeps the number small and the result inside the table.
size_t HashTable::hash(const std::string& w, size_t m) const {
    size_t hash = 0;
    for (size_t i = 0; i < w.length(); i++) {
        hash = (hash * 31 + w[i]) % m;
    }
    return hash;
}

// Probes: slots examined by one insert or search. Average and maximum are
// taken over all inserts and searches.
void HashTable::recordProbes(int probes) {
    totalProbes += probes;
    operations++;
    if (probes > maxProbes) maxProbes = probes;
}

//Resizing rehashes only live entries, so it also clears all tombstones.
void HashTable::resize() {
    std::vector<Line> old = table;
    table.assign(old.size() * 2 + 1, Line());
    liveCount = 0;
    deletedCount = 0;
    resizeCount++;
    for (const Line& e : old)
        if (e.state == SlotState::OCCUPIED) placeWithoutStats(e);
}

void HashTable::placeWithoutStats(const Line& e) {
    size_t m = table.size();
    size_t idx = hash(e.word, m);
    while (table[idx].state == SlotState::OCCUPIED) idx = (idx + 1) % m;
    table[idx] = e;
    liveCount++;
}

// Collision definition: each time an insert lands on a slot holding a
// different live word, that is one collision. Tombstones are not counted.
bool HashTable::insert(const std::string& word, int frequency) {
    if (word.empty()) return false;
    if (static_cast<double>(liveCount + deletedCount + 1) / table.size() > MAX_LOAD)
        resize();

    size_t m = table.size();
    size_t start = hash(word, m);
    int firstDeleted = -1;  // first tombstone seen: safe to reuse
    int probes = 0;

    for (size_t i = 0; i < m; i++) {
        size_t pos = (start + i) % m;
        probes++;
        Line& e = table[pos];
        if (e.state == SlotState::EMPTY) {
            // Word is definitely absent (we scanned its whole chain).
            size_t target = (firstDeleted >= 0) ? static_cast<size_t>(firstDeleted) : pos;
            if (table[target].state == SlotState::DELETED) deletedCount--;
            table[target].word = word;
            table[target].frequency = frequency;
            table[target].state = SlotState::OCCUPIED;
            liveCount++;
            recordProbes(probes);
            return true;
        }
        if (e.state == SlotState::OCCUPIED) {
            if (e.word == word) { recordProbes(probes); return false; }  // duplicate
            collisions++;
        } else if (firstDeleted < 0) {
            firstDeleted = static_cast<int>(pos);
        }
    }
    recordProbes(probes);
    return false;
}

Line* HashTable::find(const std::string& word) {
    size_t m = table.size();
    size_t start = hash(word, m);
    int probes = 0;
    for (size_t i = 0; i < m; i++) {
        size_t pos = (start + i) % m;
        probes++;
        Line& e = table[pos];
        if (e.state == SlotState::EMPTY) break;  // chain ends here
        // Tombstones are skipped, not treated as the end of the chain.
        if (e.state == SlotState::OCCUPIED && e.word == word) {
            recordProbes(probes);
            return &e;
        }
    }
    recordProbes(probes);
    return nullptr;
}

bool HashTable::remove(const std::string& word) {
    Line* e = find(word);
    if (e == nullptr) return false;
    e->state = SlotState::DELETED;
    e->word.clear();
    e->frequency = 0;
    liveCount--;
    deletedCount++;
    return true;
}

std::vector<Line> HashTable::getAllLines() const {
    std::vector<Line> result;
    for (const Line& e : table)
        if (e.state == SlotState::OCCUPIED) result.push_back(e);
    return result;
}

TableStats HashTable::getStats() const {
    TableStats s;
    s.wordCount = liveCount;
    s.tableSize = table.size();
    s.loadFactor = static_cast<double>(liveCount + deletedCount) / table.size();
    s.tombstones = deletedCount;
    s.collisions = collisions;
    s.avgProbes = operations ? static_cast<double>(totalProbes) / operations : 0.0;
    s.maxProbes = maxProbes;
    s.resizes = resizeCount;
    return s;
}