#pragma once

#include <assert.h>
#include <util/cfunc.h>

#define FATAL(msg) __assert_fail((msg), __FILE__, __LINE__, __CURRENT_FUNC__)

void pstrerror(int _errno, const char* str);
