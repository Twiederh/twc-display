#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstddef>
#include <algorithm>
class Print { public: virtual ~Print() {} virtual size_t write(uint8_t) = 0; virtual size_t write(const uint8_t *, size_t n) { return n; } };
