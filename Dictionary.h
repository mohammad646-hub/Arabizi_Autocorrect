#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <string>
#include "HashTable.h"

// Dictionary: reads the dictionary text file into the hash table and
// saves the table back to the file. One line = "word frequency".
// Bad lines are skipped with a warning so the program never crashes.
class Dictionary {
public:
    // returns how many words were loaded, or -1 if the file can't be opened
    int load(std::string filename, HashTable& table);

    // returns true if the file was saved
    bool save(std::string filename, HashTable& table);
};

#endif