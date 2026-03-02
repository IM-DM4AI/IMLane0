#include "nanoarrow/nanoarrow.h"
#include "nanoarrow/nanoarrow_ipc.h"

#include "common/arrow_lane.hpp"

#include "arrow/api.h"
#include "arrow/io/api.h"
#include "arrow/io/memory.h"
#include "arrow/ipc/api.h"
#include "arrow/ipc/writer.h"
#include "arrow/status.h"

#include <cmath>
#include <iostream>

std::shared_ptr<arrow::Table> gen_arrow_cpp_table() {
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

    return in_tbl;
}

IMLane::ArrowLaneTable ReadFromBuffer(const u_int8_t* data, int size) {
    struct ArrowBuffer input_buffer;
    ArrowBufferInit(&input_buffer);
    ArrowBufferAppend(&input_buffer, data, size);

   struct ArrowIpcInputStream input;

   ArrowIpcInputStreamInitBuffer(&input, &input_buffer);

   struct ArrowArrayStream stream;
   ArrowIpcArrayStreamReaderInit(&stream, &input, nullptr);

   struct ArrowSchema schema;
   ArrowArrayStreamGetSchema(&stream, &schema, nullptr);

   struct ArrowArray array;

   ArrowArrayStreamGetNext(&stream, &array, nullptr);

   std::cout << "Get Array length: " << array.length << std::endl;
   std::cout << "Get Array n_children: " << array.n_children << std::endl;
   std::cout << "Get Array n_buffers: " << array.n_buffers << std::endl;

   for(int64_t col = 0; col < schema.n_children; col++) {
       struct ArrowArray* column_array = array.children[col];
       struct ArrowSchema* column_schema = schema.children[col];
       
       printf("Column %lld: %s (%s)\n", 
              (long long)col, 
              column_schema->name,
              column_schema->format);

        const int32_t* values = (const int32_t*)column_array->buffers[1];
        int64_t length = column_array->length;
        
        for (int64_t i = 0; i < length; i++) {
            printf("%d ", values[i]);
        }

       std::cout << "\n";        
   }

   IMLane::ArrowLaneTable arrow_lane(schema);
   arrow_lane.AppendChunk(array);

   return arrow_lane;
}


void WriteToStream(IMLane::ArrowLaneTable* lane, ArrowBuffer *output_buffer) {
    ArrowBufferInit(output_buffer);

    ArrowIpcOutputStream output;
    ArrowIpcOutputStreamInitBuffer(&output, output_buffer);

    struct ArrowIpcWriter awriter;
    ArrowIpcWriterInit(&awriter, &output);

    struct ArrowArrayStream astream;
    lane->CreateArrayStream(&astream);
    
    ArrowError error;
    ArrowIpcWriterWriteArrayStream(&awriter, &astream, &error);

    std::cout << "Table stream size-2: " << output_buffer->size_bytes << std::endl;

    ArrowIpcWriterReset(&awriter);
    astream.release(&astream);
}


int main() {
    // Table from arrow_cpp
    auto cpp_table = gen_arrow_cpp_table();
    int col = cpp_table->num_columns(), row = cpp_table->num_rows();
    auto write_stream = 
        arrow::io::BufferOutputStream::Create(cpp_table->num_columns() * cpp_table->num_rows() * sizeof(double_t)).ValueOrDie();
    auto writer =  
        arrow::ipc::MakeStreamWriter(write_stream, cpp_table->schema()).ValueOrDie();
    
    auto status = writer->WriteTable(*cpp_table);

    status = writer->Close();

    auto write_buffer = write_stream->Finish().ValueOrDie();

    std::cout << "Table stream size: " << write_buffer->size() << std::endl;

    // Read table from stream
    IMLane::ArrowLaneTable arrow_lane = ReadFromBuffer(write_buffer->data(), write_buffer->size());

    struct ArrowBuffer output_buffer;
    WriteToStream(&arrow_lane, &output_buffer);

    // Read table from stream again
    IMLane::ArrowLaneTable arrow_lane2 = ReadFromBuffer(output_buffer.data, output_buffer.size_bytes);

    ArrowBufferReset(&output_buffer);
    
    return 0;
}
