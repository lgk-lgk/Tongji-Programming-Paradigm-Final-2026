#ifndef COCOS_ENVIRONMENT_TEST_SRC_COUNTER_H_
#define COCOS_ENVIRONMENT_TEST_SRC_COUNTER_H_

#include <cstdint>

class Counter {
 public:
  void Increment();
  std::uint64_t value() const { return value_; }

 private:
  std::uint64_t value_ = 0;
};

#endif  // COCOS_ENVIRONMENT_TEST_SRC_COUNTER_H_