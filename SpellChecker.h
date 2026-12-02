#ifndef SPELLCHECKER_H
#define SPELLCHECKER_H

#include <string>
#include <vector>
#include "HashTable.h"
#include "Normalizer.h"

// the three possible results for a word
enum Status { CORRECT, VARIANT, UNKNOWN };

// the result of checking one word
struct CheckResult {
    std::string typed;                       // what the user typed (cleaned)
    Status status;
    std::string preferred;                   // the dictionary spelling
    std::vector<std::string> suggestions;    // filled in a later step
};

// one dictionary word with its key and skeleton, used to find variants
struct VariantItem {
    std::string word;
    std::string key;
    std::string skeleton;
    int frequency;
};

// SpellChecker: checks words and sentences. A word is correct (exact match),
// a variant (same key or same skeleton) or unknown (then it gets suggestions).
// It also does autocomplete and the learning functions. The variant index
// is a copy of the table words with their keys, and it is rebuilt after
// every add, delete, rename and frequency change so it stays correct.
class SpellChecker {
public:
    SpellChecker(HashTable& t);

    // fills the variant index from the table (call after load, add, delete, rename)
    void buildIndex();

    // checks one word that is already cleaned
    CheckResult checkWord(std::string word);

    // cleans a line, then checks every word in order
    std::vector<CheckResult> checkLine(std::string line);

    // gives up to 3 suggestions (empty if nothing is close)
    std::vector<std::string> suggest(std::string word);

    // checks a text file, one line = one sentence
    // returns the number of sentences checked, or -1 if the file can't be opened
    int checkFile(std::string filename, std::vector<std::string>& lines,
                  std::vector<std::vector<CheckResult> >& results);

    // gives up to 5 words that start with the prefix, most common first
    std::vector<std::string> complete(std::string prefix);

    // learning functions, they all rebuild the variant index
    // they return 0 if ok, 1 if the input is not valid,
    // 2 if the word already exists, 3 if the word was not found
    int addWord(std::string word, int frequency);
    int deleteWord(std::string word);
    int changeSpelling(std::string oldWord, std::string newWord);
private:
    HashTable& table;
    Normalizer norm;
    std::vector<VariantItem> index;
    // number of changes needed to turn word a into word b
    int editDistance(std::string a, std::string b);
};

#endif