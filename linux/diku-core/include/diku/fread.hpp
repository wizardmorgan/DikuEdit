#pragma once

#include <cstdio>
#include <stdexcept>
#include <string>

namespace diku {

class ParseError : public std::runtime_error {
public:
    explicit ParseError(const std::string& message) : std::runtime_error(message) {}
};

char fread_letter(FILE* fp);
void fread_to_eol(FILE* fp);
int fread_number(FILE* fp);
std::string fread_word(FILE* fp);
std::string fread_string(FILE* fp);

} // namespace diku
