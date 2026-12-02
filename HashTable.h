#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include <vector>

// A slot is EMPTY (never used), OCCUPIED (live word) or DELETED (tombstone).
// Tombstones exist so deleting a word never breaks the probe chain of
// other words that were placed after it.
enum class SlotState { EMPTY, OCCUPIED, DELETED };

struct Line {
    std::string word;
    int frequency = 0;
    SlotState state = SlotState::EMPTY;
};

struct TableStats {
    size_t wordCount;
    size_t tableSize;
    double loadFactor;      // (live + tombstones) / size
    size_t tombstones;
    int collisions;
    double avgProbes;
    int maxProbes;
    int resizes;
};

// HashTable: stores the dictionary words with their frequencies.
// It uses open addressing with linear probing, my own hash function,
// a marker (tombstone) for deleted words.
class HashTable {
public:
    explicit HashTable(size_t initialSize = 101); //101 is prime, good for hash tables

    // Returns false if the word is empty or already present.
    bool insert(const std::string& word, int frequency);

    // Returns a pointer to the live line, or nullptr.
    Line* find(const std::string& word);
    bool remove(const std::string& word);
    // Copy of every live line.
    std::vector<Line> getAllLines() const;
    TableStats getStats() const;
    size_t size() const { return liveCount; }

private:
    static double MAX_LOAD;

    std::vector<Line> table;
    size_t liveCount = 0;
    size_t deletedCount = 0;
    int collisions = 0;
    int totalProbes = 0;
    int operations = 0;
    int maxProbes = 0;
    int resizeCount = 0;

    size_t hash(const std::string& w, size_t tableSize) const;
    void recordProbes(int probes);
    void resize();
    void placeWithoutStats(const Line& e);
};

#endif