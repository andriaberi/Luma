#include "source/source.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace luma {

namespace {

[[noreturn]] void cannot_read(const std::string &path) {
    std::cerr << "luma: cannot read '" << path << "': " << std::strerror(errno) << '\n';
    std::exit(1);
}

}  // namespace

Source read_source(std::string path) {
    std::FILE *fp = std::fopen(path.c_str(), "rb");
    if (!fp) cannot_read(path);

    // Read in chunks until EOF: no size guess needed, and a directory fails here with EISDIR.
    std::string text;
    char buf[4096];
    while (size_t n = std::fread(buf, 1, sizeof buf, fp)) text.append(buf, n);

    if (std::ferror(fp)) cannot_read(path);
    std::fclose(fp);

    return Source { std::move(path), std::move(text) };
}

std::string_view Source::line(int n) const {
    size_t start = 0;
    for (int i = 1; i < n && start < text.size(); i++) {
        size_t newline = text.find('\n', start);
        start = newline == std::string::npos ? text.size() : newline + 1;
    }

    size_t end = std::min(text.find('\n', start), text.size());
    if (end > start && text[end - 1] == '\r') end--;

    return std::string_view(text).substr(start, end - start);
}

}  // namespace luma
