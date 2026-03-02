#include <memory>
#include <iostream>
#include <thread>

#include "arrow/api.h"

#include "identity_table_converter.hpp"
#include "dbend/cpp/imlane_dbend.hpp"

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

int main() {
    auto context = std::make_unique<dbend::DBEndContext>();
    auto status = context->Setup();
    if (status.kind == dbend::StatusKind::ERROR) {
        std::cout << status.info << std::endl;
        return 0;
    }
    status = context->RegisterFunction("/home/IMLane_main/test/py_codes/func_add.py",
        "func_add", "my_add");
    test_execute_once(context.get());
    test_execute_once(context.get());
    test_execute_once(context.get());
    return 0;
}