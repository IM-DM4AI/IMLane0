#include <thread>

#include "pybind11/pybind11.h"
#include "pybind11/embed.h"

namespace py = pybind11;

void worker() {
    py::gil_scoped_acquire acquire;
    py::print("running");
}

int main() {
    py::initialize_interpreter();

    {
        py::gil_scoped_acquire acquire;
        py::module_ ray = py::module_::import("ray");
        py::print("==running");
        std::printf("try ray inited\n");
        ray.attr("init")(
            py::arg("address")="local",
            py::arg("log_to_driver")=true,
            py::arg("logging_level")="info"
        );
        std::printf("ray inited\n");

        {
            py::gil_scoped_release release;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    py::gil_scoped_release release;
    std::thread worker_thread(worker);

    worker_thread.join();
    return 0;
}