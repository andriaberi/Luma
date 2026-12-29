#pragma once

namespace luma {

// One lambda per node type, for std::visit.
template <typename... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;
};

}  // namespace luma
