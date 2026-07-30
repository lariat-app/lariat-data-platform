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

class GoogleCloudBlobSource : public LdpBlobSource
{
private:
    using InputStream = google::cloud::storage::ObjectReadStream;
    google::cloud::storage::Client &_client;

public:
    GoogleCloudBlobSource(google::cloud::storage::Client &client) : _client(client) {}

    bool read(const std::string_view &bucket, const std::string_view &key, uint8_t *buffer, size_t maxSize, size_t &actualSize) override
    {
        bool result(false);
        InputStream is = _client.ReadObject(std::string(bucket), std::string(key));
        result = is.status().ok();
        if (result)
        {
            is.read(reinterpret_cast<char *>(buffer), maxSize);
            actualSize = is.gcount();
            result = is.status().ok();
            if (result)
            {
                char dummy;
                is.read(&dummy, 1);
                if (is.gcount() > 0)
                {
                    LDP_ERROR("google cloud: Buffer overflow. Object is larger than maxSize (%zu bytes)", maxSize);
                    result = false; // Or handle overflow error code as required by your interface
                }
            }
            else
            {
                LDP_ERROR("google cloud: Failed to read object: %s", is.status().message().c_str());
            }
        }
        else
        {
            LDP_ERROR("google cloud: Failed to create object reader: %s", is.status().message().c_str());
        }
        return result;
    }

    bool read(const std::string_view &bucket, const std::string_view &key, std::ostream &output) override
    {
        bool result(false);
        InputStream is = _client.ReadObject(std::string(bucket), std::string(key));
        result = is.status().ok();
        if (result)
        {
            output << is.rdbuf();
            if (!is.status().ok())
            {
                LDP_ERROR("google cloud: Failed to read object: %s", is.status().message().c_str());
            }
        }
        else
        {
            LDP_ERROR("google cloud: Failed to create object reader: %s", is.status().message().c_str());
        }
        return result;
    }
};

class GoogleCloudBlobSink : public LdpBlobSink
{
private:
    google::cloud::storage::Client &_client;

public:
    GoogleCloudBlobSink(google::cloud::storage::Client &client) : _client(client) {}
    bool write(const std::string_view &bucket, const std::string_view &key, const uint8_t *buffer, size_t size) override
    {
        const std::string_view data(reinterpret_cast<const char *>(buffer), size);
        const google::cloud::StatusOr<google::cloud::storage::ObjectMetadata> status = _client.InsertObject(std::string(bucket), std::string(key), data);
        const bool result = status.ok();
        if (!result)
        {
            LDP_ERROR("google cloud: Failed to write object: %s", status.status().message().c_str());
        }
        return result;
    }

    bool write(const std::string_view &bucket, const std::string_view &key, std::istream &input) override
    {
        bool result(true);
        auto os = _client.WriteObject(std::string(bucket), std::string(key));
        os << input.rdbuf();
        if (input.bad())
        {
            LDP_ERROR("google cloud: Failed to write object: Input stream error");
            result = false;
        }

        os.Close();
        if (result)
        {
            result = os.metadata().ok();
            if (!result)
            {
                LDP_ERROR("google cloud: Failed to write object: %s", os.metadata().status().message().c_str());
            }
        }
        return result;
    }
};

class GoogleCloudBlobClient : public LdpBlobClient
{
private:
    google::cloud::storage::Client &_client;

    bool presign(const std::string &method, const std::string_view &bucket, const std::string_view &key, Callback callback, std::optional<size_t> expiration)
    {
        bool result(false);
        google::cloud::v2_37::StatusOr<std::string> url;
        if (expiration)
        {
            url = _client.CreateV4SignedUrl(method, std::string(bucket), std::string(key), google::cloud::storage::SignedUrlDuration(std::chrono::seconds(*expiration)));
        }
        else
        {
            url = _client.CreateV4SignedUrl(method, std::string(bucket), std::string(key));
        }
        if (url)
        {
            callback(url->c_str());
            result = true;
        }
        else
        {
            LDP_ERROR("google cloud: Failed to generate presigned URL: %s", url.status().message().c_str());
        }
        return result;
    }

public:
    GoogleCloudBlobClient(google::cloud::storage::Client &client) : _client(client) {}
    bool presignDownload(const std::string_view &bucket, const std::string_view &key, Callback callback, size_t expiration) override
    {
        return presign("GET", bucket, key, callback, expiration);
    }
    bool presignUpload(const std::string_view &bucket, const std::string_view &key, Callback callback, size_t expiration) override
    {
        return presign("PUT", bucket, key, callback, expiration);
    }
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

    LdpBlobSource *createSource() override
    {
        return new GoogleCloudBlobSource(*_client);
    }

    LdpBlobSink *createSink() override
    {
        return new GoogleCloudBlobSink(*_client);
    }
};