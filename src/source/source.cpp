#include "source/source.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <format>
#include <memory>
#include <utility>

#include "source/diag.h"

namespace luma {

namespace {

struct FileCloser {
    void operator()(std::FILE *fp) const { std::fclose(fp); }
};

FatalError cannot_read(const std::string &path) {
    return FatalError(std::format("luma: cannot read '{}': {}", path, std::strerror(errno)));
}

}  // namespace

Source read_source(std::string path) {
    std::unique_ptr<std::FILE, FileCloser> fp(std::fopen(path.c_str(), "rb"));
    if (!fp) throw cannot_read(path);

    // Read in chunks until EOF: no size guess needed, and a directory fails here with EISDIR.
    std::string text;
    char buf[4096];
    while (size_t n = std::fread(buf, 1, sizeof buf, fp.get())) text.append(buf, n);

    if (std::ferror(fp.get())) throw cannot_read(path);

    return Source { std::move(path), std::move(text) };
}

std::string_view source_line(const Source &src, int n) {
    const std::string &text = src.text;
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
