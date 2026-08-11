/*
 * Copyright (c) 2026 Maxtek Consulting, LLC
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

#include <ldp_plugin.hpp>

#include <miniocpp/client.h>
#include <cstring>

class MinioBlobStorageClient : public LdpBlobStorageClient
{
private:
    minio::s3::Client &_client;
public:
    MinioBlobStorageClient(minio::s3::Client &client) : _client(client) {}
    bool listBuckets(const ListBucketsCallback &callback) override;
    bool createBucket(const std::string &bucket) override;
    bool findBucket(const std::string &bucket) override;
    bool removeBucket(const std::string &bucket) override;
    bool listBlobs(const std::string &bucket, const ListBlobsCallback &callback) override;
    bool putBlob(const std::string &bucket, const std::string &key, const uint8_t *data, size_t size, const std::optional<std::string>& contentType = std::nullopt) override;
    bool putBlob(const std::string &bucket, const std::string &key, std::istream& source, const std::optional<std::string>& contentType = std::nullopt) override;
    bool getBlob(const std::string &bucket, const std::string &key, uint8_t *buffer, size_t &size, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) override;
    bool getBlob(const std::string &bucket, const std::string &key, std::ostream& sink, const std::optional<StatObjectCallback> &onMetadata = std::nullopt) override;
    bool statBlob(const std::string &bucket, const std::string &key, const StatObjectCallback &callback) override;
    bool deleteBlob(const std::string &bucket, const std::string &key) override;
    bool presignBlob(const std::string &bucket, const std::string &key, PresignOperation operation, const PresignObjectCallback &callback, const std::optional<std::chrono::seconds> &expiration) override;
};

class MinioBlobStorage : public ldp::BlobStorage
{
private:
    std::unique_ptr<minio::creds::Provider> _credentials;
    std::unique_ptr<minio::s3::Client> _client;
    bool configureBaseUrl(const std::string &baseUrl, minio::s3::BaseUrl &outBaseUrl)
    {
        bool result(false);
        if (!baseUrl.empty())
        {
            bool useHTTPs(true);
            std::string host(baseUrl);
            if (baseUrl.compare(0, 4, "http") == 0)
            {
                if (baseUrl.compare(0, 7, "http://") == 0)
                {
                    useHTTPs = false;
                    host = host.substr(7);
                }
                else if (baseUrl.compare(0, 8, "https://") == 0)
                {
                    useHTTPs = true;
                    host = host.substr(8);
                }
                // TODO: handle possible but unlikely invalid URL formats
            }
            outBaseUrl.host = host;
            outBaseUrl.https = useHTTPs;
            result = true;
        }
        else
        {
            LDP_ERROR("minio: Failed to configure base URL: 'base_url' is empty");
        }
        return result;
    }

    bool configureCredentials(const LdpConfig::Object &credentials)
    {
        bool result(false);
        LdpConfig::ObjectReader reader(credentials);
        std::optional<LdpConfig::Object> providerObjectOpt = reader.getObject("static");
        if (providerObjectOpt.has_value())
        {
            LdpConfig::ObjectReader providerObjectReader(providerObjectOpt.value());
            std::optional<std::string> accessKey = providerObjectReader.getString("access_key");
            std::optional<std::string> secretKey = providerObjectReader.getString("secret_key");
            if (accessKey.has_value() && secretKey.has_value())
            {
                // TODO: session token support
                _credentials = std::make_unique<minio::creds::StaticProvider>(accessKey.value(), secretKey.value());
                result = true;
            }
            else
            {
                LDP_ERROR("minio: Failed to configure credentials: 'access_key' or 'secret_key' not found in 'static' credentials");
            }
        }
        else
        {
            LDP_ERROR("minio: Failed to configure credentials: 'static' credentials not found");
        }
        return result;
    }

public:
    bool configure(const LdpConfig::Object &properties) override
    {
        bool result(false);
        LdpConfig::Object configObject;
        LdpConfig::ObjectReader reader(properties);
        std::optional<std::string> baseUrlString = reader.getString("base_url");
        minio::s3::BaseUrl baseUrl;
        if (baseUrlString.has_value() && configureBaseUrl(baseUrlString.value(), baseUrl))
        {
            std::optional<LdpConfig::Object> credentialsOpt = reader.getObject("credentials");
            if (credentialsOpt.has_value() && configureCredentials(credentialsOpt.value()))
            {
                _client = std::make_unique<minio::s3::Client>(baseUrl, _credentials.get());
                if (_client)
                {
                    result = true;
                }
                else
                {
                    LDP_ERROR("minio: Failed to configure MinIO plugin: Unable to create MinIO client");
                }
            }
            else
            {
                LDP_ERROR("minio: Failed to configure MinIO plugin: Failed to process 'credentials'");
            }
        }
        else
        {
            LDP_ERROR("minio: Failed to configure MinIO plugin: Failed to process 'base_url'");
        }
        return result;
    }

    LdpBlobStorageClient *createClient() override
    {
        return new MinioBlobStorageClient(*_client);
    }
};

LDP_EXPORT_BLOB_STORAGE(MinioBlobStorage)

static std::chrono::system_clock::time_point isoToTimePoint(const std::string& isoTime)
{
    int y, m, d, hr, min, sec;
    
    const int parsed = std::sscanf(isoTime.c_str(), "%d-%d-%dT%d:%d:%dZ", &y, &m, &d, &hr, &min, &sec);
    if (parsed != 6) {
        LDP_WARNING("isoToTimePoint: %d fields missing from time value", 6 - parsed);
    }

    if (m < 1 || m > 12 || d < 1 || d > 31 || hr < 0 || hr > 23 || min < 0 || min > 59 || sec < 0 || sec > 60) {
        LDP_WARNING("isoToTimePoint: one or more time fields is not within its valid range");
    }

    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);           // Year of era [0, 399]
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; // Day of year [0, 365]
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;          // Day of era
    
    const long long days_since_epoch = static_cast<long long>(era) * 146097 + static_cast<long long>(doe) - 719468;

    const long long total_seconds = (days_since_epoch * 86400) + (hr * 3600) + (min * 60) + sec;

    return std::chrono::system_clock::time_point(std::chrono::seconds(total_seconds));
}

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

bool MinioBlobStorageClient::putBlob(const std::string &bucket, const std::string &key, const uint8_t *data, size_t size, const std::optional<std::string>& contentType)
{
    bool result(false);
    minio::s3::PutObjectArgs args;
    args.bucket = bucket;
    args.object = key;
    args.buf = const_cast<char*>(reinterpret_cast<const char*>(data));
    args.size = size;
    if (contentType.has_value())
    {
        args.content_type = contentType.value();
    }
    const minio::s3::PutObjectResponse response = _client.PutObject(args);
    if (response)
    {
        result = true;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::putBlob(): Failed to put blob '%s/%s'", bucket.c_str(), key.c_str());
    }
    return result;
}

bool MinioBlobStorageClient::putBlob(const std::string &bucket, const std::string &key, std::istream& source, const std::optional<std::string>& contentType)
{
    bool result(false);
    minio::s3::PutObjectArgs args;
    args.bucket = bucket;
    args.object = key;
    args.stream = &source;
    if (contentType.has_value())
    {
        args.content_type = contentType.value();
    }
    const minio::s3::PutObjectResponse response = _client.PutObject(args);
    if (response)
    {
        result = true;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::putBlob(): Failed to put blob '%s/%s'", bucket.c_str(), key.c_str());
    }
    return result;
}

bool MinioBlobStorageClient::getBlob(const std::string &bucket, const std::string &key, uint8_t *buffer, size_t &size, const std::optional<StatObjectCallback> &onMetadata)
{
    bool result = !onMetadata.has_value() || statBlob(bucket, key, onMetadata.value());
    if (result)
    {
        size_t offset(0);
        minio::s3::GetObjectArgs args;
        args.bucket = bucket;
        args.object = key;
        args.datafunc = [buffer, &size, &offset](minio::http::DataFunctionArgs dataArgs) -> bool{
            bool result = (offset + dataArgs.datachunk.size() <= size);
            if (result)
            {
                std::memcpy(buffer + offset, dataArgs.datachunk.data(), dataArgs.datachunk.size());
                offset += dataArgs.datachunk.size();
            }
            return result;
        };
        const minio::s3::GetObjectResponse response = _client.GetObject(args);
        if (response)
        {
            size = offset;
        }
        else
        {
            LDP_ERROR("MinioBlobStorageClient::getBlob(): Failed to get blob '%s/%s'", bucket.c_str(), key.c_str());
            result = false;
        }
    }
    
    return result;
}

bool MinioBlobStorageClient::getBlob(const std::string &bucket, const std::string &key, std::ostream& sink, const std::optional<StatObjectCallback> &onMetadata)
{
    bool result = !onMetadata.has_value() || statBlob(bucket, key, onMetadata.value());
    if (result)
    {
        minio::s3::GetObjectArgs args;
        args.bucket = bucket;
        args.object = key;
        args.datafunc = [&sink](minio::http::DataFunctionArgs dataArgs) -> bool{
            sink.write(dataArgs.datachunk.data(), dataArgs.datachunk.size());
            return sink.good();
        };
        const minio::s3::GetObjectResponse response = _client.GetObject(args);
        if (!response)
        {
            LDP_ERROR("MinioBlobStorageClient::getBlob(): Failed to get blob '%s/%s'", bucket.c_str(), key.c_str());
            result = false;
        }
    }
    return result;
}

bool MinioBlobStorageClient::statBlob(const std::string &bucket, const std::string &key, const StatObjectCallback &callback)
{
    bool result(false);
    minio::s3::StatObjectArgs args;
    args.bucket = bucket;
    args.object = key;
    const minio::s3::StatObjectResponse response = _client.StatObject(args);
    if (response)
    {
        const std::string& contentType = (response.headers.Contains("Content-Type"))? response.headers.Get("Content-Type").front(): "";
        const std::chrono::system_clock::time_point lastModified = isoToTimePoint(response.last_modified.ToISO8601UTC());
        callback(contentType, response.size, lastModified);
        result = true;
    }
    else
    {
        LDP_ERROR("MinioBlobStorageClient::statBlob(): Failed to stat blob '%s/%s'", bucket.c_str(), key.c_str());
    }
    return result;
}

bool MinioBlobStorageClient::deleteBlob(const std::string &bucket, const std::string &key)
{
    bool result(true);
    minio::s3::RemoveObjectArgs args;
    args.bucket = bucket;
    args.object = key;
    const minio::s3::RemoveObjectResponse response = _client.RemoveObject(args);
    if (!response)
    {
        result = false;
        LDP_ERROR("MinioBlobStorageClient::deleteBlob(): Failed to delete blob '%s/%s': %s", bucket.c_str(), key.c_str(), response.Error().String().c_str());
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