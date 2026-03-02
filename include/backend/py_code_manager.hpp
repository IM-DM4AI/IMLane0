/** -------------------------------------------------------------------------
 * @file include/backend/py_code_manager.hpp
 * @date 2025-03-10
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_PY_CODE_MANAGER_H
#define IMLANE_PY_CODE_MANAGER_H

#include <string>
#include <unordered_map>
#include <memory>
#include <optional>
#include "common/macro.hpp"

#include "pybind11/pybind11.h"

namespace py = pybind11;

namespace IMLane {

    bool IsCallable(py::object obj);

    bool IsFunction(py::object obj);

    bool IsClass(py::object obj);

    bool IsIMUDF(py::object &obj);

    bool IsAsyncFunction(py::object &obj);

    bool IsIMModule(py::object &obj);
    bool IsAsyncIMModule(py::object &obj);

    bool IsActorHandle(py::object &obj);
    bool IsRemoteFunction(py::object &obj);

    struct IMLANE_EXPORT PyCodeObject {
        py::object func;
        std::string func_alias;

        // TODO: maybe used for job-based GC later.
        int job_refs;

        bool is_async;

        PyCodeObject(std::string alias, py::object &func):
         func(func), func_alias(alias), job_refs(1) {
            py::object wrapped_func = py::none();
            if(IsIMUDF(func)) {
                wrapped_func = func.attr("wrapped_func");
            } else {
                wrapped_func = func;
            }

            if(IsAsyncIMModule(wrapped_func)) {
                is_async = true;
            } else {
                if(IsIMModule(wrapped_func)) {
                    is_async = false;
                } else {
                    is_async = IsAsyncFunction(wrapped_func);
                }
            }
         }
    };

    class PyCodeManager {
    public:
        std::optional<PyCodeObject> FindByAlias(const std::string &alias);
        void AddCodeObject(std::string &alias, py::object func);
        void Clear();

        static py::object LoadModuleFunction(std::string &module_path, std::string &func_obj_name);

        static py::object LoadScriptFunction();
        static py::object LoadClosureFunctiion();

    private:
        std::unordered_map<std::string, PyCodeObject> func_entries;
    };
    
} // IMLane

#endif
