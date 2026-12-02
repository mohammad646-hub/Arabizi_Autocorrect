#ifndef NORMALIZER_H
#define NORMALIZER_H

#include <string>
#include <vector>

// Normalizer: cleans typed text (lowercase, no punctuation, digits are kept)
// and builds the "key" and the "skeleton" of a word. Spelling variants of
// one word get the same key.
class Normalizer {
public:
    // cleans one word, for example "Ezayak?!" becomes "ezayak"
    std::string cleanWord(std::string word);

    // splits a sentence into clean words
    std::vector<std::string> splitText(std::string text);

    // turns a word into a "key" so spelling variants get the same key
    std::string makeKey(std::string word);

    // like the key, but also drops the vowels (for words like msh)
    std::string makeSkeleton(std::string word);
};

#endif