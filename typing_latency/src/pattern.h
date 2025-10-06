//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PATTERN_H_
#define TYPING_LATENCY_SRC_PATTERN_H_

#include <string>

namespace typing_latency_tester {

// Two screen patterns with a brightness difference, created by typing.
//
// Use: Main sample loop would call CreateA CreateB repeatedly
// to sample latency for each to appear on screen.
class Pattern {
 public:
  virtual ~Pattern() {}
  // Type to move cursor from under sensor to spot needed before CreateOne
  virtual void PrePosition() const = 0;
  // Type to create pattern one  (called after two or pre)
  virtual void CreateA() const = 0;
  // Type to create pattern two  (called after one)
  virtual void CreateB() const = 0;
  // Type to restore cursor to sensor (called after last two)
  virtual void Restore() const = 0;
  virtual const char* Name() { return name_; }

 private:
  static constexpr auto name_ = "abst_base";
};

// Hash: Five hashes vs spaces.
class PatternHash : public Pattern {
  void PrePosition() const;
  // Pattern " ##### "
  void CreateA() const;
  // Pattern "       "
  void CreateB() const;
  void Restore() const;

 private:
  static constexpr auto name_ = "hash";
};

// Block: Block cursor vs spaces.
class PatternBlock : public Pattern {
  void PrePosition() const;
  // Pattern "   █   "
  void CreateA() const;
  // Pattern "       "
  void CreateB() const;
  void Restore() const;

 private:
  static constexpr auto name_ = "block";
};

// Under: Underline cursor vs hash.
class PatternUnder : public Pattern {
  void PrePosition() const;
  // Pattern "_"
  void CreateA() const;
  // Pattern "#_"
  void CreateB() const;
  void Restore() const;

 private:
  static constexpr auto name_ = "under";
};

// Hash3: Blanks vs three hashes.
class PatternHash3 : public Pattern {
  void PrePosition() const;
  // Pattern " ###_"
  void CreateA() const;
  // Pattern "_    "
  void CreateB() const;
  void Restore() const;

 private:
  static constexpr auto name_ = "hash3";
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PATTERN_H_
