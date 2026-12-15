#pragma once

#include <string>
#include <string_view>

namespace luma {

struct Source {
    std::string path;
    std::string text;
};

// Reads the whole file. Throws FatalError if it cannot be read.
Source read_source(std::string path);

// Line n (1-based) of src without its line ending; empty past the end.
std::string_view source_line(const Source &src, int n);

}  // namespace luma
