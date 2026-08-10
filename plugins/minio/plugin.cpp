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

#include <minio.hpp>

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