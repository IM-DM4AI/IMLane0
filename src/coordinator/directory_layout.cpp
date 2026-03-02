/** -------------------------------------------------------------------------
 * @file src/coordinator/directory_layout.cpp
 * @date 2025-07-01
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <filesystem>

#include "coordinator/directory_layout.hpp"

#include "common/exception.hpp"

namespace IMLane {

    namespace fs = std::filesystem;
    
    DirectoryLayout::DirectoryLayout(std::string working_dir) {
        root_dir = fs::absolute(working_dir);
    }

    void DirectoryLayout::CreateLayout() {
        if (!fs::exists(root_dir)) {
            if(!fs::create_directory(root_dir)) {
                throw InteralException("Fail to create dir layout, root_dir");
            }
            if(!fs::create_directory(GetLogDirectory())) {
                throw InteralException("Fail to create dir layout, log_dir");
            }
            if(!fs::create_directory(GetDataDirectory())) {
                throw InteralException("Fail to create dir layout, data_dir");
            }

            auto pyfunc_dir = fs::path(GetDataDirectory())/"pyfunc";
            if(!fs::create_directory(pyfunc_dir)) {
                throw InteralException("Fail to create dir layout, ray_func in data_dir");
            }

            if(!fs::create_directory(GetPackageDirectory())) {
                throw InteralException("Fail to create dir layout, pkg_dir");
            }
        } else {
            throw InteralException("Root dir already exists");
        }
    }

    std::string DirectoryLayout::GetLogDirectory() {
        return fs::path(root_dir)/log_dir;
    }

    std::string DirectoryLayout::GetDataDirectory() {
        return fs::path(root_dir)/data_dir;
    }

    std::string DirectoryLayout::GetPackageDirectory() {
        return fs::path(root_dir)/pkg_dir;
    }

    std::string DirectoryLayout::GetPyFuncDirectory() {
        return fs::path(GetDataDirectory())/pyfunc_subdir;
    }

    bool DirectoryLayout::CheckIntegrity() {
        return fs::exists(root_dir) && fs::exists(GetLogDirectory())
         && fs::exists(GetDataDirectory()) && fs::exists(GetPackageDirectory())
         && fs::exists(GetPyFuncDirectory());
    }

} // IMLane