#ifndef MINIO_HPP
#define MINIO_HPP

#include <ldp_plugin.hpp>
#include <miniocpp/client.h>

class MinioBlobStorageClient : public LdpBlobStorageClient
{
private:
    minio::s3::Client &_client;
public:
    MinioBlobStorageClient(minio::s3::Client &client);
    bool listBuckets(const ListBucketsCallback &callback) override;
    bool createBucket(const std::string &bucket) override;
    bool findBucket(const std::string &bucket) override;
    bool removeBucket(const std::string &bucket) override;
    bool listBlobs(const std::string &bucket, const ListBlobsCallback &callback) override;
    bool putBlob(const std::string &bucket, const std::string &key, const PutObjectCallback &callback, const std::optional<std::string>& contentType = std::nullopt) override;
    bool getBlob(const std::string &bucket, const std::string &key, const GetObjectCallback &callback, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) override;
    bool statBlob(const std::string &bucket, const std::string &key, const StatObjectCallback &callback) override;
    bool deleteBlob(const std::string &bucket, const std::string &key) override;
    bool presignBlob(const std::string &bucket, const std::string &key, PresignOperation operation, const PresignObjectCallback &callback, const std::optional<std::chrono::seconds> &expiration) override;
};

#endif