#include <minio.hpp>

bool MinioBlobStorageClient::listBuckets(const ListBucketsCallback &callback)
{
    bool result(false);
    const minio::s3::ListBucketsResponse response = _client.ListBuckets();
    if (response)
    {
        const std::list<minio::s3::Bucket>& bucketList = response.buckets;
        std::vector<std::string> buckets;
        if (!bucketList.empty())
        {
            buckets.reserve(bucketList.size());
            for (const minio::s3::Bucket& bucket : bucketList)
            {
                buckets.push_back(bucket.name);
            }
        }
        callback(buckets);
        result = true;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::listBuckets(): Failed to list buckets");
    }
    return result;
}

bool MinioBlobStorageClient::createBucket(const std::string &bucket)
{
    bool result(true);
    minio::s3::MakeBucketArgs args;
    args.bucket = bucket;
    const minio::s3::MakeBucketResponse response = _client.MakeBucket(args);
    if (!response)
    {
        result = false;
        LDP_ERROR("MinioBlobStorageClient::createBucket(): Failed to create bucket '%s': %s", bucket.c_str(), response.Error().String().c_str());
    }
    return result;
}

bool MinioBlobStorageClient::findBucket(const std::string &bucket)
{
    bool result(true);
    minio::s3::BucketExistsArgs args;
    args.bucket = bucket;
    const minio::s3::BucketExistsResponse response = _client.BucketExists(args);
    if (!response)
    {
        result = false;
        LDP_ERROR("MinioBlobStorageClient::findBucket(): Failed to find bucket '%s': %s", bucket.c_str(), response.Error().String().c_str());
    }
    return result;
}

bool MinioBlobStorageClient::removeBucket(const std::string &bucket)
{
    bool result(true);
    minio::s3::RemoveBucketArgs args;
    args.bucket = bucket;
    const minio::s3::RemoveBucketResponse response = _client.RemoveBucket(args);
    if (!response)
    {
        result = false;
        LDP_ERROR("MinioBlobStorageClient::removeBucket(): Failed to remove bucket '%s': %s", bucket.c_str(), response.Error().String().c_str());
    }
    return result;
}

bool MinioBlobStorageClient::listBlobs(const std::string &bucket, const ListBlobsCallback &callback)
{
    bool result(false);
    std::vector<std::string> blobs;
    minio::s3::ListObjectsArgs args;
    args.bucket = bucket;
    minio::s3::ListObjectsResult response = _client.ListObjects(args);
    if (response)
    {
        while(response)
        {
            blobs.push_back((*response).name);
            response++;
        }
        callback(blobs);
        result = true;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::listBlobs(): Failed to list blobs in bucket '%s'", bucket.c_str());
    }
    return result;
}

bool MinioBlobStorageClient::presignBlob(const std::string &bucket, const std::string &key, PresignOperation operation, const PresignObjectCallback &callback, const std::optional<std::chrono::seconds> &expiration)
{
    bool result(false);
    minio::s3::GetPresignedObjectUrlArgs presignArgs;
    presignArgs.bucket = bucket;
    presignArgs.object = key;
    if (expiration.has_value())
    {
        presignArgs.expiry_seconds = expiration.value().count();
    }
    if (operation == PresignOperation::Download)
    {
        presignArgs.method = minio::http::Method::kGet;
    }
    else if (operation == PresignOperation::Upload)
    {
        presignArgs.method = minio::http::Method::kPut;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::presign(): Invalid operation specified for presigning object '%s/%s'", bucket.c_str(), key.c_str());
        return result;
    }
    const minio::s3::GetPresignedObjectUrlResponse response = _client.GetPresignedObjectUrl(presignArgs);
    if (response)
    {
        callback(response.url);
        result = true;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::presign(): Failed to presign object '%s/%s'", bucket.c_str(), key.c_str());
    }
    return result;
}