#include "SpellChecker.h"
#include <fstream>
using namespace std;

SpellChecker::SpellChecker(HashTable& t) : table(t) {
}

void SpellChecker::buildIndex() {
    index.clear();

    vector<Line> all = table.getAllLines();
    for (size_t i = 0; i < all.size(); i++) {
        VariantItem item;
        item.word = all[i].word;
        item.key = norm.makeKey(all[i].word);
        item.skeleton = norm.makeSkeleton(all[i].word);
        item.frequency = all[i].frequency;
        index.push_back(item);
    }
}

CheckResult SpellChecker::checkWord(string word) {
    CheckResult result;
    result.typed = word;
    result.status = UNKNOWN;
    result.preferred = "";

    if (word == "") {
        return result;
    }

    // step 1: exact match, the word is correct
    if (table.find(word) != nullptr) {
        result.status = CORRECT;
        result.preferred = word;
        return result;
    }

    // step 2: same key means it is a variant of a dictionary word
    // if two words have the same key (like men and meen), we take the
    // one with the higher frequency, on a tie the first one we find
    string key = norm.makeKey(word);
    int bestFrequency = -1;
    for (size_t i = 0; i < index.size(); i++) {
        if (index[i].key == key && index[i].frequency > bestFrequency) {
            bestFrequency = index[i].frequency;
            result.preferred = index[i].word;
            result.status = VARIANT;
        }
    }
    if (result.status == VARIANT) {
        return result;
    }

    // step 3: same skeleton (no vowels), but only if exactly one word
    // has it, otherwise it is too risky (bas, bus and boss are all bs)
    string skeleton = norm.makeSkeleton(word);
    int matches = 0;
    string match = "";
    for (size_t i = 0; i < index.size(); i++) {
        // the typed word must not be longer, because we only want words
        // where vowels were dropped (msh for mesh)
        if (index[i].skeleton == skeleton && key.length() <= index[i].key.length()) {
            matches++;
            match = index[i].word;
        }
    }
    if (matches == 1) {
        result.status = VARIANT;
        result.preferred = match;
    }

    // still unknown, so look for suggestions
    if (result.status == UNKNOWN) {
        result.suggestions = suggest(word);
    }

    return result;
}

vector<CheckResult> SpellChecker::checkLine(string line) {
    vector<CheckResult> results;

    vector<string> words = norm.splitText(line);
    for (size_t i = 0; i < words.size(); i++) {
        results.push_back(checkWord(words[i]));
    }

    // learning: every dictionary word found adds 1 to its frequency,
    // but only once per sentence so repeated words are not counted twice
    vector<string> counted;
    for (size_t i = 0; i < results.size(); i++) {
        if (results[i].status == UNKNOWN) continue;

        string w = results[i].preferred;
        bool already = false;
        for (size_t j = 0; j < counted.size(); j++) {
            if (counted[j] == w) {
                already = true;
            }
        }

        if (!already) {
            Line* p = table.find(w);
            if (p != nullptr) {
                p->frequency++;
            }
            counted.push_back(w);
        }
    }

    // the index keeps a copy of the frequencies, so update it
    if (counted.size() > 0) {
        buildIndex();
    }

    return results;
}

// edit distance: the smallest number of insertions, deletions and
// letter changes needed to turn a into b
int SpellChecker::editDistance(string a, string b) {
    int n = a.length();
    int m = b.length();

    // d[i][j] = distance between the first i letters of a and the first j of b
    vector<vector<int> > d(n + 1, vector<int>(m + 1, 0));

    for (int i = 0; i <= n; i++) {
        d[i][0] = i;
    }
    for (int j = 0; j <= m; j++) {
        d[0][j] = j;
    }

    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            int cost = 1;
            if (a[i - 1] == b[j - 1]) {
                cost = 0;
            }

            // take the smallest of: delete, insert, change
            int best = d[i - 1][j] + 1;
            if (d[i][j - 1] + 1 < best) {
                best = d[i][j - 1] + 1;
            }
            if (d[i - 1][j - 1] + cost < best) {
                best = d[i - 1][j - 1] + cost;
            }
            d[i][j] = best;
        }
    }

    return d[n][m];
}

vector<string> SpellChecker::suggest(string word) {
    vector<string> result;

    // we compare keys, so 7/h and repeated letters are not counted as mistakes
    string key = norm.makeKey(word);

    // short words must match almost exactly, longer words can have more mistakes
    int maxDistance = key.length() / 3;

    // collect every dictionary word that is close enough, with its score
    vector<string> names;
    vector<int> scores;
    for (size_t i = 0; i < index.size(); i++) {
        int d = editDistance(key, index[i].key);
        if (d <= maxDistance) {
            names.push_back(index[i].word);
            // closeness counts more than frequency, so frequency is capped at 9
            int f = index[i].frequency;
            if (f > 9) {
                f = 9;
            }
            scores.push_back(f + (3 - d) * 10);
        }
    }

    // pick the best 3, one at a time
    for (int round = 0; round < 3; round++) {
        int best = -1;
        for (size_t j = 0; j < names.size(); j++) {
            if (scores[j] < 0) continue;   // already picked

            if (best == -1 || scores[j] > scores[best]) {
                best = j;
            } else if (scores[j] == scores[best] && names[j] < names[best]) {
                // same score, the word that comes first alphabetically wins
                best = j;
            }
        }

        if (best == -1) break;   // nothing left

        result.push_back(names[best]);
        scores[best] = -1;
    }

    return result;
}

int SpellChecker::checkFile(string filename, vector<string>& lines,
                            vector<vector<CheckResult> >& results) {
    ifstream file(filename);
    if (!file.is_open()) {
        return -1;
    }

    string line;
    int count = 0;

    // we stop after 10000 lines so a huge file does not freeze the program
    while (getline(file, line) && count < 10000) {
        // skip lines that have no words (empty lines, only punctuation)
        vector<string> words = norm.splitText(line);
        if (words.size() == 0) {
            continue;
        }

        lines.push_back(line);
        results.push_back(checkLine(line));
        count++;
    }

    file.close();
    return count;
}

vector<string> SpellChecker::complete(string prefix) {
    vector<string> result;

    // clean the prefix so KA and ka give the same answer
    string p = norm.cleanWord(prefix);
    if (p.length() < 2) {
        return result;
    }

    // collect every word that starts with the prefix
    vector<Line> all = table.getAllLines();
    vector<string> names;
    vector<int> freqs;
    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].word.substr(0, p.length()) == p) {
            names.push_back(all[i].word);
            freqs.push_back(all[i].frequency);
        }
    }

    // pick the best 5, one at a time (same idea as suggest)
    for (int round = 0; round < 5; round++) {
        int best = -1;
        for (size_t j = 0; j < names.size(); j++) {
            if (freqs[j] < 0) continue;   // already picked

            if (best == -1 || freqs[j] > freqs[best]) {
                best = j;
            } else if (freqs[j] == freqs[best] && names[j] < names[best]) {
                best = j;
            }
        }

        if (best == -1) break;

        result.push_back(names[best]);
        freqs[best] = -1;
    }

    return result;
}

int SpellChecker::addWord(string word, int frequency) {
    string w = norm.cleanWord(word);

    // if cleaning changed the length, the word had spaces or symbols
    if (w == "" || w.length() != word.length()) {
        return 1;
    }
    if (frequency < 1 || frequency > 100000) {
        return 1;
    }

    // insert gives false if the word is already there
    if (!table.insert(w, frequency)) {
        return 2;
    }

    buildIndex();
    return 0;
}

int SpellChecker::deleteWord(string word) {
    string w = norm.cleanWord(word);

    if (!table.remove(w)) {
        return 3;
    }

    buildIndex();
    return 0;
}

// the new spelling keeps the old frequency and the old spelling is removed
int SpellChecker::changeSpelling(string oldWord, string newWord) {
    string o = norm.cleanWord(oldWord);
    string n = norm.cleanWord(newWord);

    if (n == "" || n.length() != newWord.length()) {
        return 1;
    }

    Line* p = table.find(o);
    if (p == nullptr) {
        return 3;
    }
    if (table.find(n) != nullptr) {
        return 2;
    }

    int freq = p->frequency;
    table.remove(o);
    table.insert(n, freq);

    buildIndex();
    return 0;
}