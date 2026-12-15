#include "source/diag.h"

#include <iostream>
#include <string_view>

namespace luma {

void report(const Source &src, const CompileError &e) {
    std::cerr << src.path << ':' << e.line << ':' << e.col << ": error: " << e.what() << '\n';

    std::string_view text = source_line(src, e.line);

    // Copy tabs so the ^ lines up however the terminal draws them, and skip UTF-8
    // continuation bytes so each character before col takes one column.
    std::string marker;
    for (size_t i = 0; i < text.size() && static_cast<int>(i) < e.col - 1; i++) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) == 0x80) continue;
        marker += c == '\t' ? '\t' : ' ';
    }

    std::cerr << "    " << text << "\n    " << marker << "^\n";
}

}  // namespace luma
