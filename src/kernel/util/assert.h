#pragma once

#ifndef NDEBUG
#include <assert.h>
#define ASSERT(x) assert(x)
#define ASSUME(x) assert(x)
#else
// From mlibc
#define ASSERT(assertion) ((void)((assertion) \
		|| (__assert_fail(#assertion, __FILE__, __LINE__, __func__), 0)))
#define ASSUME(x) do { if (!(x)) __builtin_unreachable(); } while (0)
#endif
