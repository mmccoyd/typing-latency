#ifndef TYPING_LATENCY_PATTERN_H_
#define TYPING_LATENCY_PATTERN_H_

// Two screen patterns with a brightness difference, created by typing.
//
// Use: Main sample loop would call CreateA CreateB repeatedly
// to sample latency for each to appear on screen.
class Pattern {
public:
  virtual ~Pattern() {};
  // Type to move cursor from under sensor to spot needed before CreateOne
  virtual void PrePositionCursor() const = 0;
  // Type to create pattern one  (called after two or pre)
  virtual void CreateA() const = 0;
  // Type to create pattern two  (called after one)
  virtual void CreateB() const = 0;
  // Type to restore cursor to sensor (called after last two)
  virtual void RestoreCursor() const = 0;
};

// Patterns: all hashes and all spaces.
class PatternHash : public Pattern {
  void PrePositionCursor() const;
  // Pattern " ##### "
  void CreateA() const;
  // Pattern "       "
  void CreateB() const;
  void RestoreCursor() const;
};

#endif // TYPING_LATENCY_PATTERN_H_
