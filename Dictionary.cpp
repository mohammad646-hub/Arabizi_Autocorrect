#include "Dictionary.h"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace std;

int Dictionary::load(string filename, HashTable& table) {
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Could not open " << filename << endl;
        return -1;
    }

    string line;
    int lineNumber = 0;
    int loaded = 0;

    while (getline(file, line)) {
        lineNumber++;

        // skip empty lines and comment lines
        if (line == "" || line[0] == '#') {
            continue;
        }

        // split the line into the word and the number
        istringstream ss(line);
        string word;
        int frequency;
        ss >> word;
        ss >> frequency;

        // if the number could not be read, the line is bad
        if (ss.fail()) {
            cout << "Line " << lineNumber << " is bad, skipped" << endl;
            continue;
        }

        // frequency must be between 1 and 100000
        if (frequency < 1 || frequency > 100000) {
            cout << "Line " << lineNumber << " has a bad frequency, skipped" << endl;
            continue;
        }

        // insert gives false if the word is already there
        if (table.insert(word, frequency)) {
            loaded++;
        } else {
            cout << "Line " << lineNumber << " is a duplicate (" << word
                 << "), kept the first one" << endl;
        }
    }

    file.close();
    return loaded;
}

bool Dictionary::save(string filename, HashTable& table) {
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "Could not save to " << filename << endl;
        return false;
    }

    file << "# word frequency" << endl;
    file << "# frequency starts as a manual 1 to 5 estimate (5 = extremely common)" << endl;
    file << "# and grows by 1 each time the word is found in a checked sentence" << endl;

    // get every word from the table and write it
    vector<Line> all = table.getAllLines();
    for (size_t i = 0; i < all.size(); i++) {
        file << all[i].word << " " << all[i].frequency << endl;
    }

    file.close();
    return true;
}