#include "Normalizer.h"
#include <sstream>
using namespace std;

string Normalizer::cleanWord(string word) {
    string result = "";

    for (size_t i = 0; i < word.length(); i++) {
        char c = word[i];

        if (c >= 'A' && c <= 'Z') {
            // capital letter, make it lowercase
            result += c + 32;
        } else if (c >= 'a' && c <= 'z') {
            result += c;
        } else if (c >= '0' && c <= '9') {
            // keep digits because in Arabizi they are letters.
            result += c;
        }
        // everything else (punctuation, symbols) is skipped
    }

    return result;
}

vector<string> Normalizer::splitText(string text) {
    vector<string> words;
    istringstream ss(text);
    string token;

    // >> reads one piece at a time, separated by spaces
    while (ss >> token) {
        string cleaned = cleanWord(token);

        // if the piece was only punctuation (like "..."), skip it
        if (cleaned != "") {
            words.push_back(cleaned);
        }
    }

    return words;
}

// The key changes the letters that people type in different ways,
// so spelling variants of one word end up with the same key.
string Normalizer::makeKey(string word) {
    string s = "";

    for (size_t i = 0; i < word.length(); i++) {
        char c = word[i];

        if (c == '7') s += "h";          // 7abibi = habibi
        else if (c == '5') s += "kh";    // 5alas = khalas
        else if (c == '8') s += "gh";
        else if (c == '6') s += "t";
        else if (c == '9') s += "k";
        else if (c == '3') s += "a";     // 3ala = ala
        else if (c == '2') { }           // 2 is hamza, many people skip it
        else if (c == 'j') s += "g";     // jamed = gamed
        else if (c == 'q') s += "k";     // qwayes = kwayes
        else if (c == 'z') s += "s";     // ezay = esay
        else if (c == 'i') s += "e";     // izay = ezay
        else if (c == 'u') s += "o";     // bukra = bokra
        else s += c;
    }

    // remove repeated letters: yallaaa becomes yala
    string result = "";
    for (size_t i = 0; i < s.length(); i++) {
        if (result.length() == 0 || result[result.length() - 1] != s[i]) {
            result += s[i];
        }
    }

    return result;
}

// The skeleton is the key without vowels (except the first letter).
// It catches words typed without vowels, like msh for mesh.
string Normalizer::makeSkeleton(string word) {
    string key = makeKey(word);
    if (key == "") return "";

    string result = "";
    result += key[0];

    for (size_t i = 1; i < key.length(); i++) {
        char c = key[i];
        if (c != 'a' && c != 'e' && c != 'o') {
            result += c;
        }
    }

    return result;
}