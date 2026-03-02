/** -------------------------------------------------------------------------
 * @file include/common/arrow_lane.hpp
 * @date 2025-07-16
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_ARROW_LANE_H
#define IMLANE_ARROW_LANE_H

#include <vector>

#include "nanoarrow/nanoarrow.h"

namespace IMLane {

    struct ArrowLaneTable {
        ArrowSchema schema;
        std::vector<ArrowArray> chunks;
        
        ArrowLaneTable(ArrowSchema schema);
        ArrowLaneTable(){};

        void SetSchema(ArrowSchema &schema);
        void AppendChunk(ArrowArray chunk);
        int GetNumChunks();

        int CreateArrayStream(struct ArrowArrayStream* out);

        void Release();
    };

    struct ArrayStreamContext {
        ArrowLaneTable *table;
        int64_t current_chunk;
    };

    static void ArrayStreamRelease(struct ArrowArrayStream* stream) {
        if (stream->private_data != nullptr) {
            free(stream->private_data);
            stream->private_data = nullptr;
        }
        stream->release = nullptr;
    }

    static int ArrayStreamGetSchema(struct ArrowArrayStream* stream, struct ArrowSchema* out) {
        ArrayStreamContext* ctx = (ArrayStreamContext*)stream->private_data;
        return ArrowSchemaDeepCopy(&ctx->table->schema, out);
    }

    static int ArrayStreamGetNext(struct ArrowArrayStream* stream, struct ArrowArray* out) {
        ArrayStreamContext* ctx = (ArrayStreamContext*)stream->private_data;
        
        if (ctx->current_chunk >= ctx->table->GetNumChunks()) {
            out->release = nullptr;
            return NANOARROW_OK;
        }
        
        ArrowArrayMove(&ctx->table->chunks[ctx->current_chunk], out);
        ctx->current_chunk++;
        return NANOARROW_OK;
    }

    inline ArrowLaneTable::ArrowLaneTable(ArrowSchema schema): schema(schema) {}

    inline void ArrowLaneTable::SetSchema(ArrowSchema &schema) {
        this->schema = schema;
    }
    
    inline void ArrowLaneTable::AppendChunk(ArrowArray chunk) {
        chunks.push_back(chunk);
    }

    inline int ArrowLaneTable::GetNumChunks() {
        return chunks.size();
    }

    inline int ArrowLaneTable::CreateArrayStream(struct ArrowArrayStream* out) {
        ArrayStreamContext* ctx = (ArrayStreamContext*)malloc(sizeof(ArrayStreamContext));
        if (ctx == nullptr) return ENOMEM;
        
        ctx->table = this;
        ctx->current_chunk = 0;
        
        out->get_schema = ArrayStreamGetSchema;
        out->get_next = ArrayStreamGetNext;
        out->release = ArrayStreamRelease;
        out->private_data = ctx;
        
        return NANOARROW_OK;
    }

    inline void ArrowLaneTable::Release() {
        ArrowSchemaRelease(&schema);
        
        for(auto & array: chunks) {
            ArrowArrayRelease(&array);
        }
    }

} // IMLane

#endif
