/* Lariat Data Platform - Google Cloud Storage Plugin
 *
 * Copyright (C) 2026 Maxtek Consulting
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

#include <ldp_plugin.hpp>

#include <google/cloud/storage/client.h>

class GoogleBlobStorageClient : public LdpBlobStorageClient
{
private:
    google::cloud::storage::Client &_client;

public:
    GoogleBlobStorageClient(google::cloud::storage::Client &client) : _client(client) {}
    bool listBuckets(const ListBucketsCallback &callback) override;
    bool createBucket(const std::string &bucket) override;
    bool findBucket(const std::string &bucket) override;
    bool removeBucket(const std::string &bucket) override;
    bool listBlobs(const std::string &bucket, const ListBlobsCallback &callback) override;
    bool putBlob(const std::string &bucket, const std::string &key, const uint8_t *data, size_t size, const std::optional<std::string> &contentType = std::nullopt) override;
    bool putBlob(const std::string &bucket, const std::string &key, std::istream &source, const std::optional<std::string> &contentType = std::nullopt) override;
    bool getBlob(const std::string &bucket, const std::string &key, uint8_t *buffer, size_t &size, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) override;
    bool getBlob(const std::string &bucket, const std::string &key, std::ostream &sink, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) override;
    bool statBlob(const std::string &bucket, const std::string &key, const StatObjectCallback &callback) override;
    bool deleteBlob(const std::string &bucket, const std::string &key) override;
    bool presignBlob(const std::string &bucket, const std::string &key, PresignOperation operation, const PresignObjectCallback &callback, const std::optional<std::chrono::seconds> &expiration) override;
};

class GoogleCloudStorage : public ldp::BlobStorage
{
private:
    std::unique_ptr<google::cloud::storage::Client> _client;

public:
    bool configure(const LdpConfig::Object &properties) override
    {
        _client = std::make_unique<google::cloud::storage::Client>();
        return true;
    }

    LdpBlobStorageClient *createClient() override
    {
        return new GoogleBlobStorageClient(*_client);
    }
};

bool GoogleBlobStorageClient::listBuckets(const ListBucketsCallback &callback)
{
    bool result(false);
    try
    {
        google::cloud::storage::ListBucketsReader bucket_list = _client.ListBuckets();
        std::vector<std::string> buckets;
        for (auto &&bucket_metadata : bucket_list)
        {
            if (!bucket_metadata)
            {
                throw std::runtime_error("error retrieving bucket metadata: " + bucket_metadata.status().message());
            }
            buckets.push_back(bucket_metadata->name());
        }
        callback(buckets);
    }
    catch (const std::exception &e)
    {
        LDP_ERROR("GoogleBlobStorageClient::listBuckets(): %s", e.what());
    }
    return true;
}

bool GoogleBlobStorageClient::createBucket(const std::string &bucket)
{
    const google::cloud::StatusOr<google::cloud::storage::BucketMetadata> metadata = _client.CreateBucket(bucket, google::cloud::storage::BucketMetadata());
    const bool result = metadata.ok();
    if (!result)
    {
        LDP_ERROR("GoogleBlobStorageClient::createBucket(): %s", metadata.status().message());
    }
    return result;
}

bool GoogleBlobStorageClient::findBucket(const std::string &bucket)
{
    const google::cloud::StatusOr<google::cloud::storage::BucketMetadata> metadata = _client.GetBucketMetadata(bucket);
    const bool result = metadata.ok();
    if (!result)
    {
        LDP_ERROR("GoogleBlobStorageClient::findBucket(): %s", metadata.status().message());
    }
    return result;
}

bool GoogleBlobStorageClient::removeBucket(const std::string &bucket)
{
    const google::cloud::Status status = _client.DeleteBucket(bucket);
    const bool result = status.ok();
    if (!result)
    {
        LDP_ERROR("GoogleBlobStorageClient::removeBucket(): %s", status.message());
    }
    return result;
}

bool GoogleBlobStorageClient::listBlobs(const std::string &bucket, const ListBlobsCallback &callback)
{
    bool result(false);
    try
    {
        google::cloud::storage::ListObjectsReader object_list = _client.ListObjects(bucket);
        std::vector<std::string> blobs;
        for (auto &&object_metadata : object_list)
        {
            if (!object_metadata)
            {
                throw std::runtime_error("error retrieving object metadata: " + object_metadata.status().message());
            }
            blobs.push_back(object_metadata->name());
        }
        callback(blobs);
    }
    catch (const std::exception &e)
    {
        LDP_ERROR("GoogleBlobStorageClient::listBlobs(): %s", e.what());
    }
    return true;
}

bool GoogleBlobStorageClient::putBlob(const std::string &bucket, const std::string &key, const uint8_t *data, size_t size, const std::optional<std::string> &contentType)
{
    google::cloud::StatusOr<google::cloud::storage::ObjectMetadata> metadata;
    std::string_view content(reinterpret_cast<const char *>(data), size);
    if (contentType.has_value())
    {
        metadata = _client.InsertObject(bucket, key, content, google::cloud::storage::ContentType(*contentType));
    }
    else
    {
        metadata = _client.InsertObject(bucket, key, content);
    }
    const bool result = metadata.ok();
    if (!result)
    {
        LDP_ERROR("GoogleBlobStorageClient::putBlob(): %s", metadata.status().message());
    }
    return result;
}

bool GoogleBlobStorageClient::putBlob(const std::string &bucket, const std::string &key, std::istream &source, const std::optional<std::string> &contentType)
{
    bool result(false);
    google::cloud::storage::ObjectWriteStream stream;
    
    if (contentType.has_value())
    {
        stream = _client.WriteObject(bucket, key, google::cloud::storage::ContentType(*contentType));
    }
    else
    {
        stream = _client.WriteObject(bucket, key);
    }

    if (stream)
    {
        stream << source.rdbuf();
        stream.Close();
        result = stream.metadata().ok();
        if (!result)
        {
            LDP_ERROR("GoogleBlobStorageClient::putBlob(): %s", stream.metadata().status().message());
        }
    }
    else
    {
        LDP_ERROR("GoogleBlobStorageClient::putBlob(): failed to create write stream");
    }
    return result;
}

bool GoogleBlobStorageClient::getBlob(const std::string &bucket, const std::string &key, uint8_t *buffer, size_t &size, const std::optional<StatObjectCallback> &onMetadata)
{
    bool result = !onMetadata.has_value() || statBlob(bucket, key, *onMetadata);
    if (result)
    {
        google::cloud::storage::ObjectReadStream stream = _client.ReadObject(bucket, key);
        if (stream)
        {
            stream.read(reinterpret_cast<char *>(buffer), size);
            size = stream.gcount();
            result = stream.eof() && stream.status().ok();
            if (!result)
            {
                LDP_ERROR("GoogleBlobStorageClient::getBlob(): %s", stream.status().message());
            }
        }
        else
        {
            LDP_ERROR("GoogleBlobStorageClient::getBlob(): failed to create read stream");
            result = false;
        }
    }
    return result;
}

bool GoogleBlobStorageClient::getBlob(const std::string &bucket, const std::string &key, std::ostream &sink, const std::optional<StatObjectCallback> &onMetadata)
{
    bool result = !onMetadata.has_value() || statBlob(bucket, key, *onMetadata);
    if (result)
    {
        google::cloud::storage::ObjectReadStream stream = _client.ReadObject(bucket, key);
        if (stream)
        {
            sink << stream.rdbuf();
            result = stream.status().ok();
            if (!result)
            {
                LDP_ERROR("GoogleBlobStorageClient::getBlob(): %s", stream.status().message());
            }
        }
        else
        {
            LDP_ERROR("GoogleBlobStorageClient::getBlob(): failed to create read stream");
            result = false;
        }
    }
    
    return result;
}

bool GoogleBlobStorageClient::statBlob(const std::string &bucket, const std::string &key, const StatObjectCallback &callback)
{
    bool result(false);
    google::cloud::StatusOr<google::cloud::storage::ObjectMetadata> metadata = _client.GetObjectMetadata(bucket, key);
    if (metadata.ok())
    {
        const std::string contentType = metadata->content_type();
        const size_t contentLength = metadata->size();
        const std::chrono::system_clock::time_point lastModified = metadata->updated();
        callback(contentType, contentLength, lastModified);
        result = true;
    }
    else
    {
        LDP_ERROR("GoogleBlobStorageClient::statBlob(): %s", metadata.status().message());
    }
    return result;
}

bool GoogleBlobStorageClient::deleteBlob(const std::string &bucket, const std::string &key)
{
    const google::cloud::Status status = _client.DeleteObject(bucket, key);
    const bool result = status.ok();
    if (!result)
    {
        LDP_ERROR("GoogleBlobStorageClient::deleteBlob(): %s", status.message());
    }
    return result;
}

bool GoogleBlobStorageClient::presignBlob(const std::string &bucket, const std::string &key, PresignOperation operation, const PresignObjectCallback &callback, const std::optional<std::chrono::seconds> &expiration)
{
    const std::string verbs[] = {"GET", "PUT"};
    bool result(false);
    
    google::cloud::StatusOr<std::string> url;
    if (expiration.has_value())
    {
        url = _client.CreateV4SignedUrl(bucket, key, verbs[static_cast<int>(operation)], google::cloud::storage::SignedUrlDuration(expiration.value()));
    }
    else
    {
        url = _client.CreateV4SignedUrl(bucket, key, verbs[static_cast<int>(operation)]);
    }
    if (url.ok())
    {
        callback(*url);
        result = true;
    }
    else
    {
        LDP_ERROR("GoogleBlobStorageClient::presignBlob(): %s", url.status().message());
    }

    return result;
}