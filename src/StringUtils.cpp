#include "../include/StringUtils.h"

#include <string>
#include <cctype>


bool IsValidID(const std::string& s) {
    if (s.empty())
        return false;

    for (unsigned char c : s)
        if (std::isspace(c) || std::iscntrl(c))
            return false;

    return true;
}

void NormalizeName(std::string& s) {
    std::string result;
    result.reserve(s.size());

    bool space = false;

    for (unsigned char c : s) {
        if (std::isspace(c)) {
            if (!result.empty())
                space = true;
        }
        else {
            if (space)
                result.push_back(' ');

            result.push_back(static_cast<char>(c));
            space = false;
        }
    }
    s.swap(result);
}

bool IsValidName(const std::string& s) {
    if (s.empty() || s.size() > 255)
        return false;

    if (s == "0")
        return false;

    bool extraWhitespace = false;
    for (size_t i = 0; i < s.size(); i++) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (std::iscntrl(c))
            return false;

        bool whitespace = std::isspace(c);
        if (whitespace && (i == 0 || i == s.size() - 1 || extraWhitespace))
            return false;
        extraWhitespace = whitespace;
    }
    return true;
}

