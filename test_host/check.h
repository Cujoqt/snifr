#pragma once
#include <cstdio>
#include <cstring>
#include <string>
#include <functional>
#include <vector>
struct T { const char* name; void (*fn)(); };
inline std::vector<T>& tests() { static std::vector<T> t; return t; }
inline int& fails() { static int f = 0; return f; }
struct Reg { Reg(const char* n, void (*f)()) { tests().push_back({n, f}); } };
#define TEST(n) static void n(); static Reg reg_##n(#n, n); static void n()
#define CHECK(c) do { if (!(c)) { printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); fails()++; } } while (0)
#define CHECK_EQ(a, b) do { auto va = (a); auto vb = (b); if (!(va == vb)) { \
  printf("  FAIL %s:%d  %s == %s  (%s vs %s)\n", __FILE__, __LINE__, #a, #b, str(va).c_str(), str(vb).c_str()); fails()++; } } while (0)
inline std::string str(const std::string& s) { return s; }
inline std::string str(const char* s) { return s; }
template <class X> std::string str(X v) { return std::to_string((long long)v); }
