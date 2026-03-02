/** -------------------------------------------------------------------------
 * @file src/coordinator/func_manager.cpp
 * @date 2025-12-16
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "coordinator/func_manager.hpp"

namespace IMLane {

    FunctionMeta FuncManager::RegisterFunction(LoadFunctionArgs &args){
        FunctionMeta fmeta{
            .args = args,
            .instances = 0,
            .batch_size = 0,
            .standalone = false
        };
        meta_store[args.func_alias] = fmeta;
        return fmeta;
    }

    FunctionMeta FuncManager::RegisterFunction(LoadFunctionArgs &args, 
        int instances, int batch_size){
        bool standalone = (instances > 0);
        FunctionMeta fmeta{
            .args = args,
            .instances = instances,
            .batch_size = batch_size,
            .standalone = standalone
        };
        meta_store[args.func_alias] = fmeta;
        return fmeta;
    }

    std::optional<FunctionMeta> FuncManager::GetFunction(std::string alias) {
        if (meta_store.find(alias) != meta_store.end()) {
            return meta_store[alias];
        } else {
            return std::nullopt;
        }
    }

} // IMLane