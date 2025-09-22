#include "util.h"

bool operator<(const MinMax &lhs, const MinMax &rhs) {
  if (lhs.min != rhs.min) {
    return lhs.min < rhs.min;
  }
  return lhs.max < rhs.max;
}
