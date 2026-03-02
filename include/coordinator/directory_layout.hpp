/** -------------------------------------------------------------------------
 * @file include/coordinator/directory_layout.hpp
 * @date 2025-07-01
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_COORDINATOR_DIR_LAYOUT_H
#define IMLANE_COORDINATOR_DIR_LAYOUT_H

#include <string>

namespace IMLane {

    class DirectoryLayout {
    
    public:
        DirectoryLayout(std::string working_dir);

        void CreateLayout();

        std::string GetLogDirectory();
        std::string GetDataDirectory();
        std::string GetPackageDirectory();
        std::string GetPyFuncDirectory();

        bool CheckIntegrity();
    
    private:
        std::string root_dir;
        const std::string log_dir = "log";
        const std::string data_dir = "data";
        const std::string pyfunc_subdir = "pyfunc";
        const std::string pkg_dir = "pkg";
    };

} // IMLane

#endif