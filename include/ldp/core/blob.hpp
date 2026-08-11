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
 * @interface LdpBlobStorageClient
 * @brief Interface for a single connection to a blob storage resource
 */
struct LdpBlobStorageClient : LdpObject<LdpBlobStorageClient>
{
    using ListBucketsCallback = std::function<void(const std::vector<std::string> &buckets)>;
    using ListBlobsCallback = std::function<void(const std::vector<std::string> &blobs)>;
    using StatObjectCallback = std::function<void(const std::string &contentType, size_t contentLength, std::chrono::system_clock::time_point lastModified)>;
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


    virtual bool putBlob(const std::string &bucket, const std::string &key, const uint8_t *data, size_t size, const std::optional<std::string>& contentType = std::nullopt) = 0;

    /**
     * @brief Uploads a blob to the specified bucket with the given key.
     * @param bucket The name of the bucket to upload the blob to.
     * @param key The key (name) of the blob to upload.
     * @param source Input stream providing the data to be uploaded.
     * @param contentType Optional content type of the blob. If not provided, a default
     * content type will be used.
     * @return True if the upload was successful, false otherwise.
     */
    virtual bool putBlob(const std::string &bucket, const std::string &key, std::istream& source, const std::optional<std::string>& contentType = std::nullopt) = 0;


    virtual bool getBlob(const std::string &bucket, const std::string &key, uint8_t *buffer, size_t &size, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) = 0;

    /**
     * @brief Downloads a blob from the specified bucket with the given key.
     * @param bucket The name of the bucket to download the blob from.
     * @param key The key (name) of the blob to download.
     * @param sink Output stream to receive the downloaded data.
     * @param onMetadata Optional callback function to receive metadata. This will always be 
     * called before the data callback. If this function returns false, the download operation will be aborted.
     * @return True if the download was successful, false otherwise.
     */
    virtual bool getBlob(const std::string &bucket, const std::string &key, std::ostream& sink, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) = 0;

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