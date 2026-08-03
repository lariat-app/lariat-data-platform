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
    /**
     * All resources and elements will have the type ObjectType::Ptr, 
     * which is an alias for a std::unique_ptr. This means that these 
     * objects cannot be copied, and they do not need to be destroyed 
     * explicitly by the service. While it is technically possible to 
     * have a destructor MyService::~MyService(), it is safer to just 
     * use member types that destruct on their own. Elements must be 
     * declared after the resources that create them in order for the 
     * memory manager to properly deallocate them.
     */
    LdpBlobStorage::Ptr _myBlobStorage;
    LdpBlobStorageSink::Ptr _myBlobStorageSink;
public:
    bool connect(LdpConnector& connector, const LdpConfig::Object& settings) override
    {
        bool result(true);
        
        // the configuration file will have a matching resource entry "my_blob_storage"
        _myBlobStorage = connector.acquireBlobStorage("my_blob_storage");
        if (!_myBlobStorage)
        {
            /**
             * It is critical to check if the resource is a nullptr, 
             * as the service will trigger a segfault if it attempts 
             * to do anything with it. It is best to log an error and 
             * return false from the connect function, as the runtime 
             * is designed to deal with such conditions.  
             */
            result = false;
            LDP_ERROR("MyService: failed to get blob storage resource \"my_blob_storage\"");
        }

        /**
         * Elements can also be constructed here, but the _myBlobStorage 
         * object will remain valid until after the shutdown() call. In 
         * some cases it is easier to construct them on the fly as they 
         * are needed, but it might be cleaner to do it here, as it will 
         * allow the connect() call to fail, and the runtime will exit 
         * before attempting to call launch().
         */
        _myBlobStorageSink = _myBlobStorage->acquireSink();
        if (!_myBlobStorageSink)
        {
            result = false;
            LDP_ERROR("MyService: failed to create sink element from resource \"my_blob_storage\"");
        }
        return result;
    }

    int launch() override
    {
        /**
         * This should be a blocking call that does not unblock until 
         * shutdown() is called or a fatal error is encountered. For 
         * services using libevent, this is the perfect place to put 
         * event_base_dispatch(). If gRPC or some other transport that 
         * relies on background processing is used, this can be used 
         * either for idle work, or thread_sleep until the shutdown() 
         * call wakes it up. The int returned here will be treated as 
         * an exit code for the process. If it is anything other than 
         * zero, the runtime will interpret it as an error and log it 
         * accordingly. 
         */
        return 0;
    }

    void shutdown() override
    {
        /**
         * The runtime uses this function to tell the service to stop 
         * running. The runtime will call shutdown() and then wait for 
         * the launch() function to return its status code. This will 
         * never be called for a launch() function that exits on its 
         * own. It is used to give services a chance to gracefully exit 
         * when a signal is received. Any errors that occur here can 
         * be logged, but this will be invisible to the runtime.It is 
         * critical that launch() exits after shutdown(), otherwise 
         * the runtime will hang.
         */ 
    }
};

LDP_EXPORT_SERVICE(MyService)
```

TODO: cmake stuff

## Plugin

Most developers will only need to use plugins, but if one of the two 
statements is true:

1. You need  resource that is not supported by an existing plugin.
2. You want to modify a plugin to include a specific feature.

Then this might be helpful. A plugin that is modified or implemented 
from scratch can be either maintained privately, or contributed to the 
public repository via a PR. Some communication with the maintainers is 
appreciated, but in general, a plugin that is well written, consistent 
with the interface, and licensed appropriately, will be accepted into 
the project. Interface changes can be included provided that they do 
not break existing plugins.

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
private:
    // this is where implementation specific objects live
public:
    bool configure(const LdpConfig::Object& properties)
    {
        /**
         * Use the properties to initialize the implementation specific 
         * objects. This is separate from the constructor call so the 
         * best way to handle this is to construct them such that they 
         * have sane defaults and no exceptions, and allow them to fail 
         * during this initialization call. 
         */
        return true;
    }

    LdpBlobSource *createBlobSource() override
    {
        /**
         * This is an empty constructor for example purposes, but in 
         * most of the plugins, this function will pass some data from 
         * the private objects to the constructor, and include logic 
         * to check if the elements are actually initialized. In the 
         * event that the plugin was successfully constructed but is 
         * failing to construct elements, the best thing to do is log 
         * the error, delete the element, and return nullptr. This is 
         * handled cleanly by the service connector, which will also 
         * log an error when it receives a nullptr from the plugin.
         */
        new MyBlobSource();
    }

    LdpBlobSink *createBlobSink() override
    {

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

## Logging Guidelines

Both plugins and services have access to the runtime logger via the 
following macros:

`LDP_ERROR()` - something bad happened, we can't do what we need to 
do. These messages are used when a service fails to load, an element 
can't be constructed, or some operational failure occurs while using 
them.

`LDP_WARNING()` - something bad happened, but we might still be able 
to do what we need to do. For instance, a plugin might receive a bad 
value for a property, and use a default instead. This might not stop 
the plugin from functioning, but a service developer will want to be 
aware that there is a problem with their configuration.

`LDP_INFO()` - something important happened and we want everyone to 
know about it. A major state change in the runtime, a plugin loading 
for the first time, or something else that indicated a major operation 
completed successfully.

`LDP_DEBUG()` - something happened that we don't need to know about 
unless we are looking for an error. Major function steps, creating new 
elements, or anything else that helps track a point of failure.

`LDP_TRACE()` - something happened that we don't need to know about 
unless we need specific information about an error. Following branch 
logic, recording function parameters, or any other information that 
would be helpful in understanding why a function might have failed.

While these guidelines are requirements for plugin developers, they 
are merely suggestions for service developers. There is admittedly a 
gray area between debug and trace, but in general, plugin developers 
should avoid crowding log files. Some helpful examples:

+ For a loop, use `LDP_TRACE` to record the beginning and end of the 
loop. If an error occurs durring the loop, log it, but otherwise, it 
should not be necessary to log every single iteration.

+ For credentials, do not record passwords or sensitive information 
using `LDP_TRACE`. You can log the length of the string and maybe the 
address of the `char*` pointer to check for a nullptr, but service 
developers should not see plugins logging their plaintext passwords.

+ For errors that do not necessarily cause immediate problems but may 
lead to critical problems later, such as resource leaks or connections 
breaking, use `LDP_WARNING` to record the incident, then `LDP_ERROR` 
when the critical error condition has been reached.