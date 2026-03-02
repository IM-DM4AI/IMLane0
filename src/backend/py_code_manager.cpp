/** -------------------------------------------------------------------------
 * @file src/backend/py_code_manager.cpp
 * @date 2025-03-10
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <filesystem>

#include "fmt/format.h"

#include "backend/py_code_manager.hpp"
#include "common/exception.hpp"

namespace fs = std::filesystem;

namespace IMLane {

    bool IsCallable(py::object obj) {
        return py::cast<bool>(py::module::import("builtins").attr("callable")(obj));
    }

    bool IsFunction(py::object obj) {
        auto type = py::module_::import("types").attr("FunctionType");
        return py::isinstance(obj, type);
    }

    bool IsClass(py::object obj) {
        auto inspect = py::module_::import("inspect");
        return py::cast<bool>(inspect.attr("isclass")(obj));
    }

    bool IsIMModule(py::object &obj) {
        auto imxx = py::module_::import("imxx");
        auto im_module_type = imxx.attr("IMModule");
        return py::isinstance(obj, im_module_type);
    }

    bool IsAsyncIMModule(py::object &obj) {
        auto imxx = py::module_::import("imxx");
        auto im_async_module_type = imxx.attr("AsyncIMModule");
        return py::isinstance(obj, im_async_module_type);
    }

    bool IsIMUDF(py::object &obj) {
        auto imxx = py::module_::import("imxx");
        auto im_udf_type = imxx.attr("IMUDF");
        return py::isinstance(obj, im_udf_type);
    }

    bool IsAsyncFunction(py::object &obj) {
        auto asyncio = py::module_::import("asyncio");
        return py::cast<bool>(asyncio.attr("iscoroutinefunction")(obj));
    }

    bool IsActorHandle(py::object &obj) {
        auto ray = py::module_::import("ray");
        py::object ray_actor_handle_class = ray.attr("actor").attr("ActorHandle");
        return py::isinstance(obj, ray_actor_handle_class);
     }
  
     bool IsRemoteFunction(py::object &obj) {
        auto ray = py::module_::import("ray");
        py::object remote_function_class = ray.attr("remote_function").attr("RemoteFunction");
        return py::isinstance(obj, remote_function_class);
     }

    std::optional<PyCodeObject> PyCodeManager::FindByAlias(const std::string &alias) {
        auto func = func_entries.find(alias);
        if(func == func_entries.end()) {
            return std::nullopt;
        }
        return func->second;
    }

    void PyCodeManager::AddCodeObject(std::string &alias, py::object func) {
        func_entries.emplace(alias, PyCodeObject(alias, func));
    }

    void PyCodeManager::Clear() {
        {
            py::gil_scoped_acquire acquire;
            auto ray = py::module_::import("ray");
            for(auto &entry : func_entries) {
                auto func = entry.second.func;
                if(IsActorHandle(func)) {
                    ray.attr("kill")(func);
                }
            }
            func_entries.clear();
        }
    }

    py::object PyCodeManager::LoadModuleFunction(std::string &module_path,
     std::string &func_obj_name) {
        fs::path module_path_p(module_path);
        auto file_name = module_path_p.filename();

        auto ext_name = file_name.extension();
        if (ext_name.string() != ".py") {
            throw InteralException(fmt::format("{} not ends with .py", module_path));
        }

        auto load_name = file_name.stem().string();
        auto file_dir = module_path_p.parent_path().string();

        auto sys = py::module_::import("sys");
        sys.attr("path").attr("append")(file_dir);

        auto func_module = py::module_::import(load_name.c_str());

        auto func_obj = func_module.attr(func_obj_name.c_str());

        return func_obj;
    }

    py::object PyCodeManager::LoadScriptFunction() {
        return py::none();
    }

    py::object PyCodeManager::LoadClosureFunctiion() {
        return py::none();
    }
    
} // IMLane