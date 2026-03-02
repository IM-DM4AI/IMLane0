/** -------------------------------------------------------------------------
 * @file src/common/shm/arrow_c_exchange.cpp
 * @date 2025-07-16
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include "common/shm/arrow_c_exchange.hpp"
#include "nanoarrow/nanoarrow_ipc.h"

namespace IMLane {

    //TODO: add error handling.
    
    void ArrowExchange::WriteTableToMemory(std::shared_ptr<ArrowLaneTable> &table,
         const std::string & tbl_name) {
        
        struct ArrowBuffer output_buffer;
        ArrowBufferInit(&output_buffer);

        ArrowIpcOutputStream output;
        ArrowIpcOutputStreamInitBuffer(&output, &output_buffer);

        struct ArrowIpcWriter writer;
        ArrowIpcWriterInit(&writer, &output);

        struct ArrowArrayStream stream;
        table->CreateArrayStream(&stream);
        
        ArrowError error;
        ArrowIpcWriterWriteArrayStream(&writer, &stream, &error);

        auto mem_ptr = shm_manager->ConstructObject<char>(tbl_name, output_buffer.size_bytes);

        std::memcpy(mem_ptr, output_buffer.data, output_buffer.size_bytes);

        ArrowIpcWriterReset(&writer);
        stream.release(&stream);
        ArrowBufferReset(&output_buffer);
    }

    std::shared_ptr<ArrowLaneTable> ArrowExchange::ReadTableFromMemory(const std::string & tbl_name) {
        auto mem_pair = shm_manager->AquireObject<char>(tbl_name);
        auto mem_ptr = mem_pair.first;
        auto tbl_size = mem_pair.second;
        
        struct ArrowBuffer input_buffer;
        ArrowBufferInit(&input_buffer);

        ArrowBufferAppend(&input_buffer,
            mem_ptr, tbl_size);

        struct ArrowIpcInputStream input;
        ArrowIpcInputStreamInitBuffer(&input, &input_buffer);
        struct ArrowArrayStream stream;
        ArrowIpcArrayStreamReaderInit(&stream, &input, nullptr);

        struct ArrowSchema schema;
        ArrowArrayStreamGetSchema(&stream, &schema, nullptr);
        auto ret_tbl = std::shared_ptr<ArrowLaneTable>(new ArrowLaneTable(schema));

        while (true) {
            struct ArrowArray array;
            ArrowArrayStreamGetNext(&stream, &array, nullptr);

            if (array.release == nullptr) {
                break;
            }

            ret_tbl->AppendChunk(array);
        }

        ArrowArrayStreamRelease(&stream);

        return ret_tbl;
    }

} // IMLane

