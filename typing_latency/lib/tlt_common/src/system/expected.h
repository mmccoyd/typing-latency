// Imitations of std::expected and std::unexpected, though simpler
//
// They don't depend on <exception>.
// Naming follows std::exception.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_EXPECTED_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_EXPECTED_H_

#include <new>
#include <type_traits>
#include <utility>

#include "board/error_out.h"

namespace typing_latency_tester {
namespace our {

// Our std::unexpected imitation, but simple
template <typename E>
class unexpected {
 public:
  // Constructor: just from the error
  explicit unexpected(const E& error) : error_(error) {}
  // default copy/move constructors
  // default copy/move assignment operators
  // default destructor

  // Getter for the error
  const E& error() const { return error_; }

 private:
  E error_;
};

/// Our std::expected imitation, but simple
///
/// The std::expected class supports explicit construction, so we do as well.
template <typename T, typename E>
class expected {
 public:
  // Construct from expected value
  // cppcheck-suppress noExplicitConstructor
  // NOLINTNEXTLINE(runtime/explicit)
  expected(const T& value) : has_value_(true) { new (&store_.value_) T(value); }
  // cppcheck-suppress noExplicitConstructor
  // NOLINTNEXTLINE(runtime/explicit)
  expected(T&& value) : has_value_(true) {
    new (&store_.value_) T(std::move(value));
  }

  // Construct from unexpected
  // cppcheck-suppress noExplicitConstructor
  // NOLINTNEXTLINE(runtime/explicit)
  expected(const unexpected<E>& unexpected) : has_value_(false) {
    new (&store_.error_) E(unexpected.error());
  }

  // Destructor
  ~expected() {
    if (has_value_)
      store_.value_.~T();
    else
      store_.error_.~E();
  }

  // Copy constructor
  expected(const expected& other) : has_value_(other.has_value_) {
    if (other.has_value_) {
      new (&store_.value_) T(other.store_.value_);
    } else {
      new (&store_.error_) E(other.store_.error_);
    }
  }

  // Move constructor
  expected(expected&& other) noexcept : has_value_(other.has_value_) {
    if (other.has_value_) {
      new (&store_.value_) T(other.store_.value_);
    } else {
      new (&store_.error_) E(other.store_.error_);
    }
  }

  // Assignment copy
  expected& operator=(const expected& other) {
    if (this != &other) {
      this->~expected();
      has_value_ = other.has_value_;
      if (other.has_value_) {
        new (&store_.value_) T(other.store_.value_);
      } else {
        new (&store_.error_) E(other.store_.error_);
      }
    }
    return *this;
  }
  // Assignment move
  expected& operator=(expected& other) {
    if (this != &other) {
      this->~expected();
      has_value_ = other.has_value_;
      if (other.has_value_) {
        new (&store_.value_) T(std::move(other.store_.value_));
      } else {
        new (&store_.error_) E(std::move(other.store_.error_));
      }
    }
    return *this;
  }

  explicit operator bool() const { return has_value_; }
  bool has_value() const { return has_value_; }

  const T& operator*() const {
    if (has_value_) {
      return store_.value_;
    }
    error_fatal("Program internal error in expected::operator*().");
  }

  T& value() const {
    if (has_value_) {
      return store_.value_;
    }
    error_fatal("Program internal error in expected::value().");
  }

  E& error() const {
    if (!has_value_) {
      return store_.error_;
    }
    error_fatal("Program internal error in expected::error().");
  }

 private:
  // explicit expected(const E& error) : has_value_(false), ror) {}
  bool has_value_;
  union Store {
    T value_;
    E error_;
    Store() {}
    ~Store() {}
  } store_;
};

// expected<void, E> specialization
template <typename E>
class expected<void, E> {
 public:
  // Construct as expected
  expected() : has_error_(false) {}

  // Construct from unexpected
  // cppcheck-suppress noExplicitConstructor
  // NOLINTNEXTLINE(runtime/explicit)
  expected(const unexpected<E>& unexpected)
      : has_error_(true), error_(unexpected.error()) {}

  // Destructor, copy constructor, assignment: default

  explicit operator bool() const { return !has_error_; }
  bool has_value() const { return !has_error_; }

  void operator*() const {
    if (has_error_) {
      error_fatal("Program internal error in expected::operator*().");
    }
  }

  void value() const {
    if (has_error_) {
      error_fatal("Program internal error in expected::value().");
    }
  }

  E& error() const {
    if (has_error_) {
      return error_;
    }
    error_fatal("Program internal error in expected::error().");
  }

 private:
  bool has_error_;
  E error_;
};

// Helper to create unexpected
template <typename E>
unexpected<typename std::decay<E>::type> make_unexpected(E&& e) {
  return unexpected<typename std::decay<E>::type>(std::forward<E>(e));
}
}  // namespace our
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_SYSTEM_EXPECTED_H_
