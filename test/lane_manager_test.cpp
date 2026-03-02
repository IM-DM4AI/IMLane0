/** -------------------------------------------------------------------------
 * @file test/lane_manager_test.cpp
 * @date 2025-05-24
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "coordinator/lane_manager.hpp"
#include "fmt/format.h"

using namespace IMLane;

int main() {
    auto manager = std::make_unique<LaneManager>();

    auto rsrc = manager->AllocRsrc(1024);

    fmt::println("Successfully create lane resource: {}. ", rsrc->fullname);

    manager->FreeAllRsrc();

    return 0;
}