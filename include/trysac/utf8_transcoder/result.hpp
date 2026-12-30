// SPDX-License-Identifier: MIT

/// @file
/// @brief A simple Result type similar to std::expected (C++23) for C++20.
#pragma once

#include <utility>
#include <variant>

namespace trysac::utf8_transcoder {

/// @brief A type that holds either a value of type T or an error of type E.
/// @tparam T the value type.
/// @tparam E the error type.
template <typename T, typename E>
class Result {
 public:
  /// @brief Constructs a Result holding a value.
  /// @param value the value to store.
  explicit Result(const T& value) : data_(value) {}
  /// @brief Constructs a Result holding a moved value.
  /// @param value the value to move.
  explicit Result(T&& value) : data_(std::move(value)) {}
  /// @brief Constructs a Result holding an error.
  /// @param error the error to store.
  explicit Result(const E& error) : data_(error) {}
  /// @brief Constructs a Result holding a moved error.
  /// @param error the error to move.
  explicit Result(E&& error) : data_(std::move(error)) {}

  /// @brief Returns true if the Result holds a value.
  /// @return true when the Result holds a value, false when it holds an error.
  [[nodiscard]] bool has_value() const noexcept { return std::holds_alternative<T>(data_); }

  /// @brief Explicit bool conversion, true if value, false if error.
  /// @return true when the Result holds a value, false when it holds an error.
  explicit operator bool() const noexcept { return has_value(); }

  /// @brief Returns a reference to the contained value (lvalue).
  /// @return a reference to the contained value.
  /// @throws std::bad_variant_access if the Result holds an error.
  T& value() & { return std::get<T>(data_); }
  /// @brief Returns a const reference to the contained value (lvalue).
  /// @return a const reference to the contained value.
  [[nodiscard]] const T& value() const& { return std::get<T>(data_); }
  /// @brief Returns an rvalue reference to the contained value (rvalue).
  /// @return an rvalue reference to the contained value.
  T&& value() && { return std::get<T>(std::move(data_)); }

  /// @brief Returns a reference to the contained error (lvalue).
  /// @return a reference to the contained error.
  /// @throws std::bad_variant_access if the Result holds a value.
  E& error() & { return std::get<E>(data_); }
  /// @brief Returns a const reference to the contained error (lvalue).
  /// @return a const reference to the contained error.
  [[nodiscard]] const E& error() const& { return std::get<E>(data_); }
  /// @brief Returns an rvalue reference to the contained error (rvalue).
  /// @return an rvalue reference to the contained error.
  E&& error() && { return std::get<E>(std::move(data_)); }

 private:
  std::variant<T, E> data_;
};

}  // namespace trysac::utf8_transcoder
