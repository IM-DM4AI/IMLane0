#include <memory>
#include <iostream>
#include <thread>

#include "arrow/api.h"

#include "converter/identity_table_converter.hpp"
#include "dbend/cpp/imlane_dbend.hpp"

namespace dbend = IMLane::DBEnd;

std::string func_path = "/home/IMLane_main/benchmark/python_udfs/simple/func_add.py";

void test_register_function() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }
    status = context->RegisterFunction(func_path,
         "func_add", "my_add");
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }
}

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
    auto out_tbl = arrow::Table::MakeEmpty(schema).ValueOrDie();

    IMLane::DBEnd::TableConverter<arrow::Table, std::shared_ptr<arrow::Table>> converter;

    auto ine = converter.ConvertToExchange(in_tbl.get());

    std::cout << "rows: " << ine->num_rows() << std::endl; 
    
    auto status =  context->ExecuteFunction("my_add", *in_tbl.get(), out_tbl);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    std::cout << "output rows: " << out_tbl->num_rows() << std::endl;
    std::cout << "output columns: " << out_tbl->num_columns() << std::endl;

    arrow::PrettyPrintOptions opts;
    auto ps = arrow::PrettyPrint(*out_tbl, opts, &std::cout);
}

void test_single_thread_exec() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    status = context->RegisterFunction(func_path,
         "func_add", "my_add");
    
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    test_execute_once(context.get());
    test_execute_once(context.get());
    test_execute_once(context.get());
}

void test_conn(dbend::DBEndContext *context) {
    context->ConnectionTest();
}

void test_multi_thread_exec() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    status = context->RegisterFunction(func_path,
         "func_add", "my_add");

    auto context1 = std::make_unique<dbend::DBEndContext>();

    status = context1->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }
    auto context2 = std::make_unique<dbend::DBEndContext>();
    status = context2->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }
    auto context3 = std::make_unique<dbend::DBEndContext>();
    status = context3->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }
    auto context4 = std::make_unique<dbend::DBEndContext>();
    status = context4->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    for(int i =0 ; i< 1000; i++) {
        std::thread t0(test_conn, context.get());
        std::thread t1(test_conn, context1.get());
        std::thread t2(test_conn, context2.get());
        std::thread t3(test_conn, context3.get());
        std::thread t4(test_conn, context4.get());

        t0.join();
        t1.join();
        t2.join();
        t3.join();
        t4.join();
    }
    
}

void test_reg_func(dbend::DBEndContext *context) {
    auto status = context->RegisterFunction(func_path,
        "func_add", "my_add");
}

void test_multi_thread_shared_exec() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup("127.0.0.1", 7086);
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return;
    }

    status = context->RegisterFunction(func_path,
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

    // test_register_function();

    //test_single_thread_exec();
    
    //test_multi_thread_exec();

    test_multi_thread_shared_exec();

    return 0;
}
