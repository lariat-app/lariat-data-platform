/* Lariat Data Platform
 *
 * Copyright (C) 2026 Lariat.app
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef LDP_CORE_BLOB_HPP
#define LDP_CORE_BLOB_HPP

#include <ldp/common/object.hpp>

// TODO: replace with optional
const size_t LDP_BLOB_DEFAULT_EXPIRATION = 0; // Let the underlying implementation decide the expiration time

/**
 * @interface LdpBlobSource
 * @brief Interface for reading data from a blob storage source.
 */
struct LdpBlobSource : LdpObject<LdpBlobSource>
{
    /**
     * @brief Reads data from the blob storage source.
     * @param bucket The name of the bucket to read from.
     * @param key The key of the object to read.
     * @param buffer Pointer to the buffer where the data will be stored.
     * @param maxSize Maximum size of the buffer.
     * @param actualSize Actual size of the data read.
     * @return True if the read operation was successful, false otherwise.
     */
    virtual bool read(const std::string_view& bucket, const std::string_view& key, uint8_t* buffer, size_t maxSize, size_t& actualSize) = 0;
    
    /**
     * @brief Reads data from the blob storage source and writes it to an output stream.
     * @param bucket The name of the bucket to read from.
     * @param key The key of the object to read.
     * @param output The output stream where the data will be written.
     * @return True if the read operation was successful, false otherwise.
     */
    virtual bool read(const std::string_view& bucket, const std::string_view& key, std::ostream& output) = 0;
};

struct LdpBlobSink : LdpObject<LdpBlobSink>
{
    /**
     * @brief Writes data to the blob storage sink.
     * @param bucket The name of the bucket to write to.
     * @param key The key of the object to write.
     * @param buffer Pointer to the data buffer to write.
     * @param size Size of the data buffer.
     * @return True if the write operation was successful, false otherwise.
     */
    virtual bool write(const std::string_view& bucket, const std::string_view& key, const uint8_t* buffer, size_t size) = 0;

    /**
     * @brief Writes data to the blob storage sink from an input stream.
     * @param bucket The name of the bucket to write to.
     * @param key The key of the object to write.
     * @param input The input stream containing the data to write.
     * @return True if the write operation was successful, false otherwise.
     */
    virtual bool write(const std::string_view& bucket, const std::string_view& key, std::istream& input) = 0;
};

struct LdpBlobClient : LdpObject<LdpBlobClient>
{
    /**
     * @brief Callback function type for the presigned download and upload URLs.
     * @param url The presigned URL for the download or upload operation.
     */
    using Callback = std::function<void(const std::string_view&)>;

    /**
     * @brief Generates a presigned URL for downloading an object from the blob storage.
     * @param bucket The name of the bucket containing the object.
     * @param key The key of the object to download.
     * @param callback The callback function to receive the presigned URL.
     * @param expiration The expiration time for the presigned URL in seconds. If set to 0, a default expiration time will be used.
     * @return True if the presigned URL was generated successfully, false otherwise.
     */
    virtual bool presignDownload(const std::string_view& bucket, const std::string_view& key, Callback callback, size_t expiration = LDP_BLOB_DEFAULT_EXPIRATION) = 0;
    
    /**
     * @brief Generates a presigned URL for uploading an object to the blob storage.
     * @param bucket The name of the bucket to upload the object to.
     * @param key The key of the object to upload.
     * @param callback The callback function to receive the presigned URL.
     * @param expiration The expiration time for the presigned URL in seconds. If set to 0, a default expiration time will be used.
     * @return True if the presigned URL was generated successfully, false otherwise.
     */
    virtual bool presignUpload(const std::string_view& bucket, const std::string_view& key, Callback callback, size_t expiration = LDP_BLOB_DEFAULT_EXPIRATION) = 0;
};

struct LdpBlobStorage : LdpObject<LdpBlobStorage>
{
    virtual LdpBlobSource::Ptr acquireSource() = 0;
    virtual LdpBlobSink::Ptr acquireSink() = 0;
    virtual LdpBlobClient::Ptr acquireClient() = 0;
};

#endif