#include <memory>
#include <iostream>
#include <thread>

#include "nanoarrow/nanoarrow.h"
#include "nanoarrow/nanoarrow_ipc.h"

#include "common/arrow_lane.hpp"

#include "arrow/api.h"
#include "arrow/table.h"
#include "arrow/c/bridge.h"

#include "converter/identity_arrow_lane_converter.hpp"
#include "dbend/c/imlane_dbend.hpp"

namespace dbend = IMLane::DBEnd;

void test_execute_once(dbend::DBEndContext *context) {
    auto field_a = arrow::field("A", arrow::int32());
    auto field_b = arrow::field("B", arrow::int32());
    auto schema = arrow::schema({field_a, field_b});

    auto a_builder = arrow::Int32Builder();
    auto b_builder = arrow::Int32Builder();

    auto s = a_builder.Append(1);
    s = a_builder.Append(2);

    s = b_builder.Append(10);
    s = b_builder.Append(20);

    std::shared_ptr<arrow::Array> a_col;
    std::shared_ptr<arrow::Array> b_col;

    s = a_builder.Finish(&a_col);
    s = b_builder.Finish(&b_col);

    auto in_tbl = arrow::Table::Make(schema, {
        a_col,
        b_col
    });

    auto batch = in_tbl->CombineChunksToBatch().ValueOrDie();

    struct ArrowArray nano_array;
    struct ArrowSchema nano_schema;

    ArrowSchemaInit(&nano_schema);

    auto astatus = arrow::ExportSchema(*schema, &nano_schema);

    IMLane::ArrowLaneTable inlane_tbl(nano_schema);

    auto out_tbl = std::make_shared<IMLane::ArrowLaneTable>();

    astatus = arrow::ExportRecordBatch(*batch, &nano_array);

    std::cout << "\nSuccessfully converted to nanoarrow!" << std::endl;
    std::cout << "Rows: " << nano_array.length << std::endl;
    std::cout << "Columns: " << nano_schema.n_children << std::endl;

    inlane_tbl.AppendChunk(nano_array);

    if(context) {
        auto status =  context->ExecuteFunction("my_add", inlane_tbl, out_tbl);
        if (status.kind == dbend::StatusKind::ERROR) {
            std::cout << status.info << std::endl;
            return;
        }

        std::cout << "output rows: " << out_tbl->chunks[0].length << std::endl;
        std::cout << "output columns: " << out_tbl->schema.n_children << std::endl;
    }

}

void test_execute_once_push_pull(dbend::DBEndContext *context) {
    auto field_a = arrow::field("A", arrow::int32());
    auto field_b = arrow::field("B", arrow::int32());
    auto schema = arrow::schema({field_a, field_b});

    auto a_builder = arrow::Int32Builder();
    auto b_builder = arrow::Int32Builder();

    auto s = a_builder.Append(1);
    s = a_builder.Append(2);

    s = b_builder.Append(10);
    s = b_builder.Append(20);

    std::shared_ptr<arrow::Array> a_col;
    std::shared_ptr<arrow::Array> b_col;

    s = a_builder.Finish(&a_col);
    s = b_builder.Finish(&b_col);

    auto in_tbl = arrow::Table::Make(schema, {
        a_col,
        b_col
    });

    auto batch = in_tbl->CombineChunksToBatch().ValueOrDie();

    struct ArrowArray nano_array;
    struct ArrowSchema nano_schema;

    ArrowSchemaInit(&nano_schema);

    auto astatus = arrow::ExportSchema(*schema, &nano_schema);

    IMLane::ArrowLaneTable inlane_tbl(nano_schema);

    auto out_tbl = std::make_shared<IMLane::ArrowLaneTable>();

    astatus = arrow::ExportRecordBatch(*batch, &nano_array);

    std::cout << "\nSuccessfully converted to nanoarrow!" << std::endl;
    std::cout << "Rows: " << nano_array.length << std::endl;
    std::cout << "Columns: " << nano_schema.n_children << std::endl;

    inlane_tbl.AppendChunk(nano_array);

    if(context) {
        auto exec_ctx =  context->ExecuteFunctionPush("my_add", inlane_tbl, out_tbl);
        bool is_finished = false;
        while(true) {
            is_finished = exec_ctx->ExecuteFuncTryPull();
            if(is_finished){
                break;
            }
        }
        std::cout << "output rows: " << out_tbl->chunks[0].length << std::endl;
        std::cout << "output columns: " << out_tbl->schema.n_children << std::endl;
    }

}

void test_single_thread_exec_push_pull() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    status = context->RegisterFunction("/home/IMLane_main/test/py_codes/func_add.py",
         "func_add", "my_add");
    
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }
    
    test_execute_once_push_pull(context.get());
}

void test_single_thread_exec() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    status = context->RegisterFunction("/home/IMLane_main/test/py_codes/func_add.py",
         "func_add", "my_add");
    
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    test_execute_once(context.get());
    test_execute_once(context.get());
    test_execute_once(context.get());
}

void test_multi_thread_shared_exec() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (!status.IsOk()) {
        std::cout << status.info << std::endl;
        return;
    }

    status = context->RegisterFunction("/home/IMLane_main/test/py_codes/func_add.py",
        "func_add", "my_add");

    for(int i =0 ; i<  500; i++) {
        std::thread t0(test_execute_once, context.get());
        std::thread t1(test_execute_once, context.get());
        std::thread t2(test_execute_once, context.get());
        std::thread t3(test_execute_once, context.get());
        std::thread t4(test_execute_once, context.get());

        t0.join();
        t1.join();
        t2.join();
        t3.join();
        t4.join();
    }
}

int main() {

    //test_single_thread_exec();

   // test_multi_thread_shared_exec();

    test_single_thread_exec_push_pull();

    return 0;
}
