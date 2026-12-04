#pragma once

#include <Config/Require.hpp>
#include <iterator>

namespace pokesim::types {
template <typename Type>
struct listReference {
 private:
  const Type* listBegin;
  const Type* listEnd;

 public:
  template <typename List>
  constexpr listReference(const List& list) : listBegin(list.data()), listEnd(std::next(listBegin, list.size())) {}

  constexpr const Type* begin() const { return listBegin; }
  constexpr const Type* end() const { return listEnd; }
  constexpr Type at(std::size_t index) const {
    POKESIM_REQUIRE(index < size(), "Accessing out of bounds.");
    return *std::next(begin(), index);
  }
  constexpr std::size_t size() const { return std::distance(listBegin, listEnd); }
};
}  // namespace pokesim::types
