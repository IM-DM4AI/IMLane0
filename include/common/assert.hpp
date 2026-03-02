/** -------------------------------------------------------------------------
 * @file include/common/assert.hpp
 * @date 2025-02-25
 * @brief Assert ON/OFF
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_ASSERT_H
#define IMLANE_ASSERT_H


#ifdef IM_DEBUG
#include <assert.h>
#include <cstdio>
#define ASSERT(condition) assert(condition)

#else
#define ASSERT(condition) 
#endif

#endif