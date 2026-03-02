/** -------------------------------------------------------------------------
 * @file src/common/shm/arrow_cpp_exchange.cpp
 * @date 2025-04-11
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#include <memory>
#include "arrow/api.h"

#include "arrow/c/abi.h"
#include "arrow/c/bridge.h"
#include "arrow/c/helpers.h"
#include "arrow/io/api.h"
#include "arrow/io/memory.h"
#include "arrow/ipc/api.h"
#include "arrow/ipc/writer.h"
#include "arrow/status.h"

#include "common/shm/arrow_cpp_exchange.hpp"

namespace IMLane {

    void ArrowExchange::WriteTableToMemory(std::shared_ptr<arrow::Table> &table, const std::string & tbl_name) {
            int col = table->num_columns(), row = table->num_rows();
            ASSIGN_ARROW_LOG_IF_ERROR(stream, 
                arrow::io::BufferOutputStream::Create(table->num_columns() * table->num_rows() * sizeof(double_t)));
            ASSIGN_ARROW_LOG_IF_ERROR(writer, 
                arrow::ipc::MakeStreamWriter(stream, table->schema()));

            auto status = writer->WriteTable(*table);
            if(!status.ok()) {
                throw DataExchangeException(status.ToString() + ", " +status.message());
            }
            status = writer->Close();
            if(!status.ok()){
                throw DataExchangeException(status.ToString() + ", " + status.message());
            }
            ASSIGN_ARROW_LOG_IF_ERROR(buffer, 
                stream->Finish());

            auto mem_ptr = shm_manager->ConstructObject<char>(tbl_name, buffer->size());

            std::memcpy(mem_ptr, buffer->data(), buffer->size());
    }
    
    std::shared_ptr<arrow::Table> ArrowExchange::ReadTableFromMemory(const std::string & tbl_name) {
            auto mem_pair = shm_manager->AquireObject<char>(tbl_name);
            auto mem_ptr = mem_pair.first;
            auto tbl_size = mem_pair.second;

            std::shared_ptr<arrow::Buffer> buffer = arrow::Buffer::Wrap(mem_ptr, tbl_size);
            std::shared_ptr<arrow::io::InputStream> input = std::make_shared<arrow::io::BufferReader>(buffer);
            ASSIGN_ARROW_LOG_IF_ERROR(reader, 
                arrow::ipc::RecordBatchStreamReader::Open(input));
        
            std::vector<std::shared_ptr<arrow::RecordBatch>> batches;
            while (true) {
                ASSIGN_ARROW_LOG_IF_ERROR(batch_meta, 
                    reader->ReadNext());
                std::shared_ptr<arrow::RecordBatch> batch = batch_meta.batch;
                if (batch == nullptr) {
                    break;
                }
                batches.push_back(batch);
            }

            ASSIGN_ARROW_LOG_IF_ERROR(table, 
                arrow::Table::FromRecordBatches(reader->schema(), batches));

            return table;
        }

} // IMLane
