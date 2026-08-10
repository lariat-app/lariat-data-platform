/*
 * Copyright (c) 2026 Lariat.app
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef LDP_CORE_BLOB_HPP
#define LDP_CORE_BLOB_HPP

/**
 * @file ldp/core/blob.hpp
 * @brief Defines the LdpBlobStorageClient interface and related structures for blob storage operations.
 * @author John R Patek Sr <johnpatek2@gmail.com>
 */

#include <ldp/common/object.hpp>

/**
 * @struct LdpBlobReadOptions
 * @brief Options for reading data from a blob storage source.
 */
struct LdpBlobReadOptions
{
    /**
     * @brief Callback function type for reading metadata of a blob object.
     * @param contentType The content type of the blob object.
     * @param contentLength The size of the blob object in bytes.
     * @param lastModified The last modified timestamp of the blob object.
     * @return True if the metadata was processed successfully, false otherwise.
     */
    using MetadataCallback = std::function<bool(const std::string &contentType, size_t contentLength, std::chrono::system_clock::time_point lastModified)>;
    
    /**
     * @brief Callback function type for reading data of a blob object.
     * @param data Pointer to the data buffer containing the blob object data.
     * @param size The size of the data buffer in bytes.
     * @return True if the data was processed successfully, false otherwise.
     */
    using DataCallback = std::function<bool(const uint8_t *data, size_t size)>;

    /**
     * @param onMetadata Callback function for reading metadata. This is optional and 
     * is only used if the caller wants to receive metadata information prior to the 
     * actual read operation. If this function returns false, the read operation will 
     * be aborted.
     */
    std::optional<MetadataCallback> onMetadata;

    /**
     * @param onData Callback function for reading data of the blob object. If this function
     * returns false the read operation will be aborted. The callback may be fired more 
     * than once, depending on how the underlying implementation handles streaming.
     */
    DataCallback onData;
};

/**
 * @struct LdpBlobWriteOptions
 * @brief Options for writing data to a blob storage destination.
 */
struct LdpBlobWriteOptions
{
    /**
     * @brief Callback function type for writing data to a blob object.
     * @param data Pointer to the data buffer containing the data to be written.
     * @param size Reference to the size of the write buffer. The callback may 
     * modify the size to reflect the actual number of bytes written.
     * @return True if the data was written successfully, false otherwise.
     */
    using DataCallback = std::function<bool(uint8_t *data, size_t& size)>;
    
    /**
     * @param maxSize The maximum size of the blob object to be written. If specified, 
     * the underlying implementation may attempt to optimize the write operation as a 
     * one-shot upload. There is no inherent penalty to use this parameter, unless the 
     * write operation exceeds the maximum size, in which case the operation will fail.
     */
    std::optional<size_t> maxSize;
    
    /**
     * @param contentType The content type of the blob object. If not specified, the 
     * underlying implementation will provide a default content type. Although the 
     * default type is usually consistent across implementations, this behavior is not 
     * guaranteed.
     */
    std::optional<std::string> contentType;
    
    /**
     * @param onData The callback function for writing data to the blob object. If the 
     * callback returns false, the write operation will be aborted. The callback will be 
     * fired until the size of the write buffer is less than the value passed.
     */
    DataCallback onData;
};

struct LdpBlobPresignOptions
{
    enum class Operation
    {
        Download,
        Upload
    };
    
    /**
     * @brief Callback function type for the presigned download and upload URLs.
     * @param url The presigned URL for the download or upload operation.
     */
    using PresignCallback = std::function<void(const std::string &url)>;

    Operation operation;

    std::optional<std::chrono::seconds> expiration;

    PresignCallback onPresign;
};

/**
 * @interface LdpBlobStorageClient
 * @brief Interface for a single connection to a blob storage resource
 */
struct LdpBlobStorageClient : LdpObject<LdpBlobStorageClient>
{
    using ListBucketsCallback = std::function<void(const std::vector<std::string> &buckets)>;
    using ListBlobsCallback = std::function<void(const std::vector<std::string> &blobs)>;
    using StatObjectCallback = std::function<void(const std::string &contentType, size_t contentLength, std::chrono::system_clock::time_point lastModified)>;
    using GetObjectCallback = std::function<bool(std::istream& stream)>;
    using PutObjectCallback = std::function<bool(std::ostream& stream)>;
    using PresignObjectCallback = std::function<void(const std::string &url)>;
    
    enum PresignOperation
    {
        Download,
        Upload
    };

    /**
     * @brief Lists all buckets in the blob storage resource.
     * @param callback Callback function to receive the list of bucket names.
     * @return True if the operation was successful, false otherwise.
     */
    virtual bool listBuckets(const ListBucketsCallback &callback) = 0;

    /**
     * @brief Creates a new bucket in the blob storage resource.
     * @param bucket The name of the bucket to create.
     * @return True if the bucket was created successfully, false otherwise.
     */
    virtual bool createBucket(const std::string &bucket) = 0;

    /**
     * @brief Checks if a bucket exists in the blob storage resource.
     * @param bucket The name of the bucket to check.
     * @return True if the bucket exists, false otherwise.
     */
    virtual bool findBucket(const std::string &bucket) = 0;

    /**
     * @brief Removes a bucket from the blob storage resource.
     * @param bucket The name of the bucket to remove.
     * @return True if the bucket was removed successfully, false otherwise.
     */
    virtual bool removeBucket(const std::string &bucket) = 0;

    /**
     * @brief Lists all blobs in a specified bucket.
     * @param bucket The name of the bucket to list blobs from.
     * @param callback Callback function to receive the list of blob names.
     * @return True if the operation was successful, false otherwise.
     */
    virtual bool listBlobs(const std::string &bucket, const ListBlobsCallback &callback) = 0;

    /**
     * @brief Uploads a blob to the specified bucket with the given key.
     * @param bucket The name of the bucket to upload the blob to.
     * @param key The key (name) of the blob to upload.
     * @param callback Callback function to provide the data to be uploaded.
     * @param contentType Optional content type of the blob. If not provided, a default
     * content type will be used.
     * @return True if the upload was successful, false otherwise.
     */
    virtual bool putBlob(const std::string &bucket, const std::string &key, const PutObjectCallback &callback, const std::optional<std::string>& contentType = std::nullopt) = 0;

    /**
     * @brief Downloads a blob from the specified bucket with the given key.
     * @param bucket The name of the bucket to download the blob from.
     * @param key The key (name) of the blob to download.
     * @param callback Callback function to receive the downloaded data.
     * @param onMetadata Optional callback function to receive metadata. This will always be 
     * called before the data callback. If this function returns false, the download operation will be aborted.
     * @return True if the download was successful, false otherwise.
     */
    virtual bool getBlob(const std::string &bucket, const std::string &key, const GetObjectCallback &callback, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) = 0;

    /**
     * @brief Retrieves metadata for a blob in the specified bucket with the given key.
     * @param bucket The name of the bucket containing the blob.
     * @param key The key (name) of the blob to retrieve metadata for.
     * @param callback Callback function to receive the metadata information.
     * @return True if the operation was successful, false otherwise.
     */
    virtual bool statBlob(const std::string &bucket, const std::string &key, const StatObjectCallback &callback) = 0;

    /**
     * @brief Deletes a blob from the specified bucket with the given key.
     * @param bucket The name of the bucket containing the blob.
     * @param key The key (name) of the blob to delete.
     * @return True if the deletion was successful, false otherwise.
     */
    virtual bool deleteBlob(const std::string &bucket, const std::string &key) = 0;

    /**
     * @brief Generates a presigned URL for downloading or uploading a blob.
     * @param bucket The name of the bucket containing the blob.
     * @param key The key (name) of the blob for which to generate the presigned URL.
     * @param operation The type of operation (download or upload) for which to generate the presigned URL.
     * @param callback Callback function to receive the generated presigned URL.
     * @param expiration Optional expiration time for the presigned URL. If not provided, a default expiration time will be used.
     * @return True if the presigned URL was generated successfully, false otherwise.
     */
    virtual bool presignBlob(const std::string &bucket, const std::string &key, PresignOperation operation, const PresignObjectCallback &callback, const std::optional<std::chrono::seconds>& expiration = std::nullopt) = 0;
};

/**
 * @interface LdpBlobStorage
 */
struct LdpBlobStorage : LdpObject<LdpBlobStorage>
{
    using ClientPool = LdpObjectPool<LdpBlobStorageClient>;

    /**
     * @brief Acquires a blob client for generating presigned URLs for download and upload operations.
     * @return A unique pointer to the acquired blob client.
     */
    virtual LdpBlobStorageClient::Ptr acquireClient() = 0;

    /**
     * @brief Creates a pool of blob clients
     * @param size The number of blob clients to create in the pool.
     * @return A unique pointer to the created blob client pool.
     */
    ClientPool::Ptr clientPool(size_t size)
    {
        return LdpObjectPoolBuilder<LdpBlobStorageClient, LdpBlobStorage, &LdpBlobStorage::acquireClient>::build(size, this);
    }
};

#endif