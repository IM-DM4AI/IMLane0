/** -------------------------------------------------------------------------
 * @file include/common/messages/msg_encoder.hpp
 * @date 2025-07-08
 * @brief Description of the file
 * -------------------------------------------------------------------------
 */

#ifndef IMLANE_MESSAGE_ENCODER_H
#define IMLANE_MESSAGE_ENCODER_H

#include <string>
#include <arpa/inet.h>
#include <cstring>
#include <vector>

#include "common/exception.hpp"

namespace IMLane {

    static const uint32_t DBEND_MSG_MAGIC = 0xCAFEBABE;
    static const size_t DBEND_MSG_HEADER_SIZE = 8; 
    
    class MessageEncoder {
    public:
        static std::string Encode(const std::string& payload) {
            std::string packet;
            packet.reserve(DBEND_MSG_HEADER_SIZE + payload.size());

            uint32_t magic = htonl(DBEND_MSG_MAGIC);
            packet.append(reinterpret_cast<char*>(&magic), 4);
            
            uint32_t length = htonl(payload.size());
            packet.append(reinterpret_cast<char*>(&length), 4);

            packet += payload;
            
            return packet;
        }
    
        static bool DecodeHeader(const std::string& data, uint32_t& out_length) {
            if (data.size() < DBEND_MSG_HEADER_SIZE) {
                return false;
            }
            
            uint32_t magic;
            memcpy(&magic, data.data(), 4);
            magic = ntohl(magic);
            
            if (magic != DBEND_MSG_MAGIC) {
                return false;
            }
            
            memcpy(&out_length, data.data() + 4, 4);
            out_length = ntohl(out_length);
            
            return true;
        }
    };
        
        
        class MessageDecoder {
        private:
            std::string buffer;
            enum { NEED_HEADER, NEED_BODY } state = NEED_HEADER;
            uint32_t body_length = 0;
            
        public:
            std::vector<std::string> feed(const char* data, size_t len) {
                buffer.append(data, len);
                std::vector<std::string> complete_messages;
                
                while (true) {
                    if (state == NEED_HEADER) {
                        if (buffer.size() < DBEND_MSG_HEADER_SIZE) {
                            break;
                        }
                        
                        uint32_t magic;
                        memcpy(&magic, buffer.data(), 4);
                        magic = ntohl(magic);
                        
                        if (magic != DBEND_MSG_MAGIC) {
                            throw InteralException("Invalid dbend message magic.");
                        }
                        
                        memcpy(&body_length, buffer.data() + 4, 4);
                        body_length = ntohl(body_length);
                        
                        buffer.erase(0, DBEND_MSG_HEADER_SIZE);
                        state = NEED_BODY;
                    }
                    
                    if (state == NEED_BODY) {
                        if (buffer.size() < body_length) {
                            break;
                        } 
                        
                        complete_messages.emplace_back(
                            buffer.data(), 
                            body_length
                        );
                        buffer.erase(0, body_length);
                        state = NEED_HEADER;
                    }
                }
                
                return complete_messages;
            }
    };

} // IMLane

#endif