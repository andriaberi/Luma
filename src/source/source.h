#pragma once

#include <string>
#include <string_view>

namespace luma {

struct Source {
    std::string path;
    std::string text;

    // Line n (1-based) without its line ending; empty past the end.
    std::string_view line(int n) const;
};

// Reads the whole file; prints an error and exits 1 if it cannot be read.
Source read_source(std::string path);

}  // namespace luma
