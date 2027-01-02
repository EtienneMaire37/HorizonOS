#pragma once

_Static_assert(__SIZEOF_INT128__ == 16, "Toolchain doesn't support 128bit integers");
typedef unsigned __int128 uint128_t;
typedef __int128 int128_t;

