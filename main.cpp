/*
 * ARABIZI AUTOCORRECT - CSCE 1101 Assignment 2
 *
 * Name / IDs: Mohammad Alwakeel / 900254883
 *
 * OVERVIEW
 * A console program that checks Egyptian Arabic written in Arabizi
 * (Latin letters and digits like 3, 7, 2, 5, 8). It tells the user if each
 * word is correct, a spelling variant of a dictionary word, or unknown.
 * For unknown words it gives up to 3 suggestions. It also does autocomplete
 * and learns: the user can add, delete and change words, and the frequency
 * of a word grows when the word is used in a checked sentence.
 *
 * FEATURE MAP
 * F1 Dictionary      data/dictionary.txt, Dictionary.cpp: load(), save()
 * F2 Hash table      HashTable.cpp: insert(), find(), remove(), resize(), getStats()
 * F3 Spelling variants  Normalizer.cpp: makeKey(), makeSkeleton();
 *                    SpellChecker.cpp: checkWord(), buildIndex()
 * F4 Sentence check  SpellChecker.cpp: checkLine(), checkFile();
 *                    Normalizer.cpp: splitText(), cleanWord()
 * F5 Suggestions     SpellChecker.cpp: suggest(), editDistance()
 * F6 Autocomplete    SpellChecker.cpp: complete()
 * F7 Learning        SpellChecker.cpp: addWord(), deleteWord(), changeSpelling(),
 *                    checkLine() (frequency +1); Dictionary.cpp: save()
 * F8 Interface       main.cpp: main() menu, readInt(), readText() and the
 *                    functions called from the menu
 *
 * DICTIONARY METHOD
 * I used ChatGPT to help collect the words for the dictionary,
 * then I checked them and removed duplicates.
 * File format: one word per line as "word frequency". Lines that start
 * with # and empty lines are ignored. Bad lines and duplicates are skipped
 * with a warning that has the line number (the first duplicate is kept).
 * Preferred spelling rule: (lowercase, digits
 * for Arabic letters (3 7 2 5 8), no spaces, one spelling per word)
 * Frequency: a manual estimate from 1 (rare) to 5 (extremely common), not
 * measured from real data. It grows by 1 when the word is found in a
 * checked sentence (once per sentence), and the new value is saved.
 *
 * HASH TABLE
 * Open addressing with linear probing. Hash function:
 * hash = (hash * 31 + character) % size for every character, so the
 * order of the letters matters. Digits are normal characters.
 * The table starts at size 101 and grows to size * 2 + 1 when
 * (words + deleted slots) / size is more than 0.7.
 * Deleted slots count because they make probe chains longer
 * and could fill the table. Delete uses a marker (tombstone): find skips it
 * and insert can reuse it, so other words are never lost.
 * Statistics: collision = an insert lands on a slot with a DIFFERENT word.
 * Probe = one slot looked at during an insert or a find. The average and
 * maximum are over all inserts and finds.
 *
 * SPELLING VARIANTS (typed -> dictionary word)
 * Every word gets a "key" and two words with the same key are variants.
 * 1. Repeated letters: yallaaa -> yalla, tamaaam -> tamam, kwayeees -> kwayes
 * 2. Digit vs letter (7=h, 5=kh, 8=gh, 3=a, 2 ignored):
 *    habibi -> 7abibi, haga -> 7aga, ayez -> 3ayez
 * 3. Vowel swaps (i=e, u=o): izay -> ezay, bukra -> bokra, kulo -> kolo
 * 4. Similar consonants (z=s, j=g, q=k): esay -> ezay, jamed -> gamed,
 *    qwayes -> kwayes
 * 5. Dropped vowels (the key without vowels, called the skeleton):
 *    msh -> mesh, tmam -> tamam, kwys -> kwayes
 * The skeleton is only used if nothing else matched, only if exactly one
 * dictionary word has that skeleton, and only if the typed word is not
 * longer than the dictionary word. (Found by testing: mashee must not match
 * mesh.) bas, bus and boss all have the skeleton "bs", so "bs" is unknown.
 * If two dictionary words have the same key (men and meen, fe/fi style
 * pairs), an exact match is always correct, and a variant goes to the word
 * with the higher frequency.
 *
 * RANKING OF SUGGESTIONS
 * Only for unknown words. Closeness is the edit distance between the KEYS
 * of the typed word and a dictionary word, so digit/letter and repeated
 * letter differences do not count as mistakes. A word is a candidate only
 * if distance <= (key length / 3), so short words must match almost
 * exactly. Score = frequency (capped at 9) + (3 - distance) * 10. Closeness
 * matters most and frequency breaks ties. Ties after that go to the word
 * that comes first alphabetically. The best 3 are shown. If there is no
 * candidate, the program says "no reasonable suggestion".
 * Autocomplete: needs 2 or more characters (case ignored), shows the 5 most
 * frequent words with that start, ties alphabetical.
 *
 * BUILD / RUN
 * Run from the repo folder (the one that contains data/):
 *   g++ -std=c++17 -Wall -Wextra -o arabizi main.cpp HashTable.cpp Dictionary.cpp Normalizer.cpp SpellChecker.cpp
 *   ./arabizi        (on Windows: .\arabizi.exe)
 * Test sentences: data/test_sentences.txt (menu option 2).
 *
 * AI LOG
 * 1. Claude: I asked it to help me set up the repo and the .gitignore file.
 * 
 * 2. ChatGPT: I asked it to help me write the dictionary, and it gave me a
 * list of 300 words. I checked them and removed duplicates.
 * 
 * 3. Claude: Asked whether my first HashTable.h was enough for the F2 spec, and to list only problems, with no fixes.
 * it gave ma a list of issues: the illegal in-class static const double, 
 * the size/size() name clash, no tombstone/slot-state support, 
 * a weak statistics design, and the hash(word, freq) signature.
 * I used that to improve my design and implementation.
 * 
 * 4. Claude: Asked whether my spelling-variation ideas (u/o, i/e, vowel omission) 
 * were good examples, without help finding more.
 * response: Confirmation that vowel substitution and omission are valid, distinct kinds. 
 * It also pointed out that I had only two or three real kinds and hinted at non-vowel directions
 *
 * 5. Claude: Asked for a way to split the words of a sentence in C++
 * response: Two complete splitWords functions: one using std::istringstream, 
 * one splitting on non-alphanumeric characters with isalnum. And explained how they work.
 * Used istringstream version in Normalizer.cpp.
 * 
 * 6. Claude: Asked for a way to decide which words to suggest for an unknown word
 * response: It suggested using distance, gave me An overview of approaches 
 * (Levenshtein, Damerau-Levenshtein, weighted costs, normalized forms, prefix matching, n-grams) 
 * and design points (threshold, tie-breaking by frequency, limit on suggestions, empty case)
 * Used distance in SpellChecker.cpp, with frequency and alphabetical tie-breaking.
 * 
 * 7. Claude: Asked for code snippets (not a full function) for an edit distance function.
 * response: It gave me code snippets from the function editDistance() in SpellChecker.cpp, 
 * which I completed, then used.
 * 
 * 8. Claude: Asked it to help me write the header comment for this file.
 */

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "HashTable.h"
#include "Dictionary.h"
#include "Normalizer.h"
#include "SpellChecker.h"
using namespace std;

// the dictionary file, we run the program from the repo folder
const string DICTIONARY_FILE = "data/dictionary.txt";

// reads a whole number between low and high
// asks again if the input is not valid, returns false if the input ended
bool readInt(string prompt, int low, int high, int& value) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) {
            return false;
        }

        // read a number from the line, nothing else is allowed after it
        istringstream ss(line);
        int x;
        string extra;
        if (ss >> x && !(ss >> extra) && x >= low && x <= high) {
            value = x;
            return true;
        }

        cout << "Please enter a number from " << low << " to " << high << "." << endl;
    }
}

// reads a line of text that is not empty and not too long
// returns false if the input ended
bool readText(string prompt, string& text) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) {
            return false;
        }

        // check that there is at least one character that is not a space
        bool empty = true;
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
                empty = false;
            }
        }

        if (empty) {
            cout << "The input cannot be empty." << endl;
        } else if (line.length() > 1000) {
            cout << "The input is too long (1000 characters is the maximum)." << endl;
        } else {
            text = line;
            return true;
        }
    }
}

// prints the result of one word
void showResult(CheckResult r) {
    cout << "  " << r.typed << " : ";
    if (r.status == CORRECT) {
        cout << "correct";
    } else if (r.status == VARIANT) {
        cout << "variant, preferred spelling is " << r.preferred;
    } else {
        cout << "unknown";
        if (r.suggestions.size() == 0) {
            cout << " (no reasonable suggestion)";
        } else {
            cout << ", did you mean:";
            for (size_t i = 0; i < r.suggestions.size(); i++) {
                cout << " " << r.suggestions[i];
            }
        }
    }
    cout << endl;
}

void checkSentenceMenu(SpellChecker& checker) {
    string line;
    if (!readText("Type a sentence: ", line)) return;

    vector<CheckResult> results = checker.checkLine(line);
    if (results.size() == 0) {
        cout << "No words found in that sentence." << endl;
        return;
    }
    for (size_t i = 0; i < results.size(); i++) {
        showResult(results[i]);
    }
}

void checkFileMenu(SpellChecker& checker) {
    string filename;
    if (!readText("File name: ", filename)) return;

    vector<string> lines;
    vector<vector<CheckResult> > results;
    int n = checker.checkFile(filename, lines, results);

    if (n == -1) {
        cout << "Could not open " << filename << endl;
        return;
    }
    if (n == 0) {
        cout << "The file has no sentences." << endl;
        return;
    }

    for (size_t i = 0; i < lines.size(); i++) {
        cout << "Sentence " << i + 1 << ": " << lines[i] << endl;
        for (size_t j = 0; j < results[i].size(); j++) {
            showResult(results[i][j]);
        }
    }
    cout << n << " sentences checked." << endl;
}

void autocompleteMenu(SpellChecker& checker) {
    string prefix;
    if (!readText("Type the beginning of a word: ", prefix)) return;

    Normalizer norm;
    if (norm.cleanWord(prefix).length() < 2) {
        cout << "Please type at least 2 characters." << endl;
        return;
    }

    vector<string> words = checker.complete(prefix);
    if (words.size() == 0) {
        cout << "No words start with that." << endl;
        return;
    }
    for (size_t i = 0; i < words.size(); i++) {
        cout << "  " << words[i] << endl;
    }
}

void addMenu(SpellChecker& checker) {
    string word;
    int frequency;
    if (!readText("New word (letters and digits only): ", word)) return;
    if (!readInt("Frequency (1 = rare, 5 = extremely common): ", 1, 5, frequency)) return;

    int code = checker.addWord(word, frequency);
    if (code == 0) cout << "Word added." << endl;
    else if (code == 1) cout << "Not valid. Use only letters and digits, no spaces." << endl;
    else if (code == 2) cout << "That word is already in the dictionary." << endl;
}

void deleteMenu(SpellChecker& checker) {
    string word;
    if (!readText("Word to delete: ", word)) return;

    int code = checker.deleteWord(word);
    if (code == 0) cout << "Word deleted." << endl;
    else cout << "That word is not in the dictionary." << endl;
}

void changeMenu(SpellChecker& checker) {
    string oldWord, newWord;
    if (!readText("Current spelling: ", oldWord)) return;
    if (!readText("New preferred spelling: ", newWord)) return;

    int code = checker.changeSpelling(oldWord, newWord);
    if (code == 0) cout << "Spelling changed. The old spelling is now a variant if it is similar." << endl;
    else if (code == 1) cout << "Not valid. Use only letters and digits, no spaces." << endl;
    else if (code == 2) cout << "The new spelling is already in the dictionary." << endl;
    else cout << "The current spelling is not in the dictionary." << endl;
}

void statsMenu(HashTable& table) {
    TableStats s = table.getStats();
    cout << "Words: " << s.wordCount << endl;
    cout << "Table size: " << s.tableSize << endl;
    cout << "Load factor (words + deleted slots) / size: " << s.loadFactor << endl;
    cout << "Deleted slots: " << s.tombstones << endl;
    cout << "Collisions (an insert lands on a different word): " << s.collisions << endl;
    cout << "Average probes per insert/search: " << s.avgProbes << endl;
    cout << "Maximum probes: " << s.maxProbes << endl;
    cout << "Resizes: " << s.resizes << endl;
}

void saveMenu(Dictionary& dict, HashTable& table) {
    if (dict.save(DICTIONARY_FILE, table)) {
        cout << "Dictionary saved." << endl;
    }
}

int main() {
    HashTable table;
    Dictionary dict;

    int loaded = dict.load(DICTIONARY_FILE, table);
    if (loaded == -1) {
        cout << "Starting with an empty dictionary." << endl;
    } else {
        cout << loaded << " words loaded." << endl;
    }

    SpellChecker checker(table);
    checker.buildIndex();

    while (true) {
        cout << endl;
        cout << "===== Arabizi Autocorrect =====" << endl;
        cout << "1. Check a sentence" << endl;
        cout << "2. Check a file" << endl;
        cout << "3. Autocomplete" << endl;
        cout << "4. Add a word" << endl;
        cout << "5. Delete a word" << endl;
        cout << "6. Change a preferred spelling" << endl;
        cout << "7. Statistics" << endl;
        cout << "8. Save the dictionary" << endl;
        cout << "9. Exit" << endl;

        int choice;
        if (!readInt("Choose (1-9): ", 1, 9, choice)) {
            cout << endl << "Input ended, goodbye." << endl;
            break;
        }

        if (choice == 1) checkSentenceMenu(checker);
        else if (choice == 2) checkFileMenu(checker);
        else if (choice == 3) autocompleteMenu(checker);
        else if (choice == 4) addMenu(checker);
        else if (choice == 5) deleteMenu(checker);
        else if (choice == 6) changeMenu(checker);
        else if (choice == 7) statsMenu(table);
        else if (choice == 8) saveMenu(dict, table);
        else {
            string answer;
            if (readText("Save before exit? (y/n): ", answer)) {
                if (answer[0] == 'y' || answer[0] == 'Y') {
                    saveMenu(dict, table);
                }
            }
            cout << "Goodbye." << endl;
            break;
        }
    }

    return 0;
}