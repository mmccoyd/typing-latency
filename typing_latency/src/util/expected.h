// Imitations of C++23 std::expected and std::unexpected, though simpler
//
// They don't depend on <exception> for the don't-do-this cases.
// Naming follows std::exception.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_EXPECTED_H_
#define TYPING_LATENCY_SRC_UTIL_EXPECTED_H_

#include <Keyboard.h>  // for debugging

#include <new>          // placement new
#include <type_traits>  // decay
#include <utility>      // move()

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

// Our std::expected imitation, but simple
template <typename T, typename E>
class expected {
 public:
  // Construct from expected value
  expected(const T& value) : has_value_(true) { new (&store_.value_) T(value); }
  expected(T&& value) : has_value_(true) {
    new (&store_.value_) T(std::move(value));
  }

  // Construct from unexpected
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
  expected(expected&& other) : has_value_(other.has_value_) {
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
    Keyboard.print("Program internal error in operator*(). Hanging.\n");
    while (true) {
    }
  }

  T& value() const {
    if (has_value_) {
      return store_.value_;
    }
    Keyboard.print("Program internal error in value(). Hanging.\n");
    while (true) {
    }
  }

  E& error() const {
    if (!has_value_) {
      return store_.error_;
    }
    Keyboard.print("Program internal error in error(). Hanging.\n");
    while (true) {
    }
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
  expected(const unexpected<E>& unexpected)
      : has_error_(true), error_(unexpected.error()) {}

  // Destructor, copy constructor, assignment: default

  explicit operator bool() const { return !has_error_; }
  bool has_value() const { return !has_error_; }

  void operator*() const {
    if (has_error_) {
      Keyboard.print("Program internal error in operator*(). Hanging.\n");
      while (true) {
      }
    }
  }

  void value() const {
    if (has_error_) {
      Keyboard.print("Program internal error in value(). Hanging.\n");
      while (true) {
      }
    }
  }

  E& error() const {
    if (has_error_) {
      return error_;
    }
    Keyboard.print("Program internal error in error(). Hanging.\n");
    while (true) {
    }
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
#endif  // TYPING_LATENCY_SRC_UTIL_EXPECTED_H_
