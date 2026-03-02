/** -------------------------------------------------------------------------
 * @file include/coordinator/func_manager.hpp
 * @date 2025-12-16
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_COORDINATOR_FUNC_MANAGER_HPP
#define IMLANE_COORDINATOR_FUNC_MANAGER_HPP

#include <optional>
#include <string>
#include <unordered_map>

#include "common/messages/msg_defines.hpp"

namespace IMLane {

    struct FunctionMeta {
        LoadFunctionArgs args;
        int instances;
        int batch_size;
        bool standalone;
    };

    class FuncManager {
    public:
        FunctionMeta RegisterFunction(LoadFunctionArgs &args);
        FunctionMeta RegisterFunction(LoadFunctionArgs &args, int instances, int batch_size);
        std::optional<FunctionMeta> GetFunction(std::string alias);

    private:
        std::unordered_map<std::string, FunctionMeta> meta_store;
    };
} // IMLane

#endif