/* Lariat Data Platform - MinIO Plugin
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

#include <cstring>

#include <miniocpp/client.h>

class MinioBlobSource : public LdpBlobSource
{
private:
    minio::s3::Client &_client;
    LdpLogger &_logger;

    bool read(const std::string_view &bucket, const std::string_view &key, minio::s3::GetObjectArgs &args)
    {
        bool result(false);
        args.bucket = std::string(bucket);
        args.object = std::string(key);
        auto response = _client.GetObject(args);
        if (response)
        {
            result = true;
        }
        else
        {
            _logger.error("minio: Failed to read object: %s", response.Error().String());
        }
        return result;
    }

public:
    MinioBlobSource(minio::s3::Client &client, LdpLogger &logger) : _client(client), _logger(logger) {}

    bool read(const std::string_view &bucket, const std::string_view &key, uint8_t *buffer, size_t maxSize, size_t &actualSize) override
    {
        minio::s3::GetObjectArgs args;
        actualSize = 0;
        args.datafunc = [&buffer, maxSize, &actualSize](minio::http::DataFunctionArgs dataArgs)
        {
            bool result(false);
            if ((actualSize + dataArgs.datachunk.size()) <= maxSize)
            {
                std::memcpy(buffer + actualSize, dataArgs.datachunk.data(), dataArgs.datachunk.size());
                actualSize += dataArgs.datachunk.size();
                result = true;
            }
            return result;
        };
        return read(bucket, key, args); // Return true if the read operation was successful, false otherwise.
    }

    bool read(const std::string_view &bucket, const std::string_view &key, std::ostream &output) override
    {
        minio::s3::GetObjectArgs args;
        args.datafunc = [&output](minio::http::DataFunctionArgs dataArgs)
        {
            output.write(dataArgs.datachunk.data(), dataArgs.datachunk.size());
            return true; // Continue reading
        };
        return read(bucket, key, args); // Return true if the read operation was successful, false otherwise.
    }
};

class MinioBlobSink : public LdpBlobSink
{
private:
    minio::s3::Client &_client;
    LdpLogger &_logger;
    bool write(const std::string_view &bucket, const std::string_view &key, minio::s3::PutObjectArgs &args)
    {
        bool result(false);
        args.bucket = std::string(bucket);
        args.object = std::string(key);
        auto response = _client.PutObject(args);
        if (response)
        {
            result = true;
        }
        else
        {
            _logger.error("minio: Failed to write object: %s", response.Error().String());
        }
        return result;
    }

public:
    MinioBlobSink(minio::s3::Client &client, LdpLogger &logger) : _client(client), _logger(logger) {}

    bool write(const std::string_view &bucket, const std::string_view &key, const uint8_t *buffer, size_t size) override
    {
        minio::s3::PutObjectArgs args;
        args.buf = reinterpret_cast<char *>(const_cast<uint8_t *>(buffer));
        args.size = size;
        return write(bucket, key, args); // Return true if the write operation was successful, false otherwise.
    }

    bool write(const std::string_view &bucket, const std::string_view &key, std::istream &input) override
    {
        // Implement the logic to write data to MinIO using the provided input stream.
        minio::s3::PutObjectArgs args;
        args.stream = &input;
        return write(bucket, key, args);
    }
};

class MinioBlobClient : public LdpBlobClient
{
private:
    minio::s3::Client &_client;
    LdpLogger &_logger;
    bool presign(const std::string_view &bucket, const std::string_view &key, minio::s3::GetPresignedObjectUrlArgs &args, Callback callback)
    {
        bool result(false);
        args.bucket = std::string(bucket);
        args.object = std::string(key);
        auto response = _client.GetPresignedObjectUrl(args);
        if (response)
        {
            callback(response.url);
            result = true;
        }
        else
        {
            _logger.error("minio: Failed to generate presigned URL: %s", response.Error().String());
        }
        return result;
    }

public:
    MinioBlobClient(minio::s3::Client &client, LdpLogger &logger) : _client(client), _logger(logger) {}
    bool presignDownload(const std::string_view &bucket, const std::string_view &key, Callback callback, size_t expiration = LDP_BLOB_DEFAULT_EXPIRATION) override
    {
        minio::s3::GetPresignedObjectUrlArgs args;
        args.method = minio::http::Method::kGet;
        return presign(bucket, key, args, callback); // Return true if the presigned URL was generated successfully, false otherwise.
    }

    bool presignUpload(const std::string_view &bucket, const std::string_view &key, Callback callback, size_t expiration = LDP_BLOB_DEFAULT_EXPIRATION) override
    {
        minio::s3::GetPresignedObjectUrlArgs args;
        args.method = minio::http::Method::kPut;
        return presign(bucket, key, args, callback); // Return true if the presigned URL was generated successfully, false otherwise.
    }
};

class MinioBlobStorage : public ldp::BlobStorage
{
private:
    std::unique_ptr<minio::creds::Provider> _credentials;
    std::unique_ptr<minio::s3::Client> _client;
    LdpLogger *_logger;
    bool configureBaseUrl(const std::string_view &baseUrl, LdpLogger &logger, minio::s3::BaseUrl &outBaseUrl)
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
            logger.error("minio: Failed to configure base URL: 'base_url' is empty");
        }
        return result;
    }

    bool configureCredentials(const LdpConfig::Object &credentials, LdpLogger &logger)
    {
        bool result(false);
        LdpConfig::ObjectReader reader(credentials);
        LdpConfig::Object providerObject;
        if (reader.getObject("static", providerObject))
        {
            std::string_view accessKey;
            std::string_view secretKey;
            LdpConfig::ObjectReader staticReader(providerObject);
            if (staticReader.getString("access_key", accessKey) && staticReader.getString("secret_key", secretKey))
            {
                // TODO: session token support
                _credentials = std::make_unique<minio::creds::StaticProvider>(std::string(accessKey), std::string(secretKey));
                result = true;
            }
            else
            {
                logger.error("minio: Failed to configure credentials: 'access_key' or 'secret_key' not found in 'static' credentials");
            }
        }
        else
        {
            logger.error("minio: Failed to configure credentials: 'static' credentials not found");
        }
        return result;
    }

public:
    bool configure(const LdpConfig &config, LdpLogger &logger) override
    {
        bool result(false);
        LdpConfig::Object configObject;
        if (config.getObject(configObject))
        {
            LdpConfig::ObjectReader reader(configObject);
            std::string_view baseUrlString;
            minio::s3::BaseUrl baseUrl;
            if (reader.getString("base_url", baseUrlString) && configureBaseUrl(baseUrlString, logger, baseUrl))
            {
                LdpConfig::Object credentials;
                if (reader.getObject("credentials", credentials) && configureCredentials(credentials, logger))
                {
                    _client = std::make_unique<minio::s3::Client>(baseUrl, _credentials.get());
                    if (_client)
                    {
                        _logger = &logger;
                        result = true;
                    }
                    else
                    {
                        logger.error("minio: Failed to configure MinIO plugin: Unable to create MinIO client");
                    }
                }
                else
                {
                    logger.error("minio: Failed to configure MinIO plugin: Failed to process 'credentials'");
                }
            }
            else
            {
                logger.error("minio: Failed to configure MinIO plugin: Failed to process 'base_url'");
            }
        }
        else
        {
            logger.error("minio: Failed to configure MinIO plugin: Invalid configuration");
        }
        return result;
    }

    LdpBlobSource *createSource() override
    {
        return new MinioBlobSource(*_client, *_logger);
    }

    LdpBlobSink *createSink() override
    {
        return new MinioBlobSink(*_client, *_logger);
    }
};