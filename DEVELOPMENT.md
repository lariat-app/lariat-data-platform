# LDP Dev Guide

A comprehensive guide to developing your own...

## Service

As a service development platform, it should be unsurprising that the 
process of developing services is relatively straightforward:

```c++
#include <ldp_service.hpp>

class MyService : public ldp::Service
{
private:
    // this is a resource we will need in our service
    LdpBlobStorage::Ptr _myBlobStorage;
public:
    bool connect(LdpConnector& connector) override
    {
        bool result(true);
        
        // the configuration file will have a matching resource entry "my_blob_storage"
        _myBlobStorage = connector.acquireBlobStorage("my_blob_storage");
        if (!_myBlobStorage)
        {
            result = false;
            LDP_ERROR("MyService: failed to get blob storage resource \"my_blob_storage\"");
        }

        return result;
    }

    int launch() override
    {
        // do something that blocks until shutdown
        return 0;
    }

    void shutdown() override
    {
        // unblock the loop started in launch() 
    }
};

LDP_EXPORT_SERVICE(MyService)
```

TODO: cmake stuff

## Plugin

Most developers will only need to use plugins, but if one of the two 
statements is true:

1. You need a cloud resource that is not supported by one an existing 
plugin.
2. You want to modify a plugin to support a specific feature.

Then this might be helpful. A plugin that is modified or implemented 
from scratch can be either maintained privately, or contributed to the 
public repository via a PR. Some communication with the maintainers is 
appreciated, but in general, a plugin that is well written, consistent 
with the interface, and licensed appropriately, will be accepted into 
the project.

A plugin should implement a single interface, for this example we will 
use `LdpBlobStorage`:

```c++
#include <ldp_plugin.hpp>

class MyBlobSource : public LdpBlobSource
{
public:
    MyBlobSource()
    {

    }

    // for reading a single block
    bool read(const std::string_view &bucket, const std::string_view &key, uint8_t *buffer, size_t maxSize, size_t &actualSize) override
    {
        // do something here
        return true;    
    }

    // for reading multiple blocks
    bool read(const std::string_view &bucket, const std::string_view &key, std::ostream &output) override
    {
        // do something here
        return true;
    }
};

class MyBlobSink : public LdpBlobSink
{
public:
    MyBlobSink()
    {

    }
};

class MyBlobClient : public LdpBlobClient
{
public:

};

// ldp::BlobStorage is a template for LdpBlobStorage
class MyBlobStorage : public ldp::BlobStorage
{
    bool configure(const LdpConfig& config)
    {
        // Do something with the config
        return true;
    }

    LdpBlobSource *createBlobSource() override
    {
        new
    }
};

LDP_EXPORT_BLOB_STORAGE(MyBlobStorage)
```

A few helpful notes:

+ The constructors for your elements should never throw exceptions, as 
the factory loader is not designed to catch them across the DLL. If they 
fail, just log the error and let all of the subsequent operations fail.

+ Use the implementation templates as often as possible. So if there is 
a class `ldp::Element`, it is preferable to `LdpElement`, as the former 
will have a lot of the heavy lifting already resolved, and it will just 
be a matter of platform specific implementation details.

+ If you are making a plugin that you wish to contribute to the project, 
add a `LICENSE`, `README.md`, and a sample JSON config. This will improve 
the experience for people trying to run their service using your plugin.

TODO: cmake stuff

## Runtime

Don't do this from scratch!

Nothing is stopping you, it's MIT license. But it's a lot of work for 
very little reward. You will need to write your own:

+ Logger(easy enough)
+ Configuration parser(slighlty harder but still easy)
+ Service loader(mildly difficult)
+ Plugin loader(moderately difficult)

Even if you manage to do these things, you will ultimately still have 
the same plugins and same services you started with. In other words, a 
good learning exercise, not much more.

Contributions to the runtime via issues and PRs are always welcome, as 
the existing runtime is meant to be sufficient, not perfect. But they 
will be treated with a higher level of scrutiny than a plugin, as they 
have a more significant impact on the entire platform.