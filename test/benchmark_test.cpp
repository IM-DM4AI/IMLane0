#include <memory>
#include <iostream>
#include <thread>
#include <chrono>

#include "dbend/cpp/imlane_dbend.hpp"

namespace dbend = IMLane::DBEnd;

void test_sched_lane_latency() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    auto start = std::chrono::high_resolution_clock::now();
    for(int i=0; i < 1000; i++) {
        context->SchedLaneRound();
    }
    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "Total elapsed time: " << duration.count() << " ms" << std::endl;
    std::cout << "Sched round latency: " << duration.count()/1000 << " ms" << std::endl;
}

int main() {

    test_sched_lane_latency();

    return 0;
}