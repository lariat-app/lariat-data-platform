#include <ldp_plugin.hpp>

#include <algorithm>
#include <mutex>
#include <deque>
#include <queue>
#include <string>

namespace mailbox
{
    struct Message
    {
        enum State
        {
            Empty,
            Writing,
            Pending,
            Reading,
        };
        std::vector<uint8_t> data;
        size_t size;
        State state;
    };

    class Mailbox
    {
    private:
        std::mutex _mutex;
        std::condition_variable _empty;
        std::condition_variable _pending;
        std::vector<Message> _messages;
    public:
        Mailbox() = default;
        bool initialize(size_t maxCount, size_t maxSize)
        {
            const bool validMaxCount = maxCount > 0;
            const bool validMaxSize = maxSize > 0;
            if (!validMaxCount)
            {
                LDP_ERROR("Mailbox::initialize: maxCount must be greater than 0");
            }
            if (!validMaxSize)
            {
                LDP_ERROR("Mailbox::initialize: maxSize must be greater than 0");
            }
            if (validMaxCount && validMaxSize)
            {
                LDP_TRACE("Mailbox::initialize: initializing mailbox with maxCount=%zu, maxSize=%zu", maxCount, maxSize);
                _messages.resize(maxCount);
                for (auto &message : _messages)
                {
                    message.data.resize(maxSize);
                    message.size = 0;
                    message.state = Message::Empty;
                }
            }
            return true;
        }

        std::optional<size_t> getEmptyIndex()
        {
            std::optional<size_t> result;
            std::lock_guard<std::mutex> lock(_mutex);
            for (size_t i = 0; i < _messages.size(); ++i)
            {
                if (_messages[i].state == Message::Empty)
                {
                    _messages[i].state = Message::Writing;
                    result = i;
                }
            }
            return result;
        }

        std::optional<size_t> getPendingIndex(std::chrono::milliseconds timeout)
        {
            std::optional<size_t> result;
            std::unique_lock<std::mutex> lock(_mutex);
            _pending.wait_for(lock, timeout, [this]
                              { return std::any_of(_messages.begin(), _messages.end(), [](const Message &message)
                                                   { return message.state == Message::Pending; }); });
            for (size_t i = 0; i < _messages.size(); ++i)
            {
                if (_messages[i].state == Message::Pending)
                {
                    _messages[i].state = Message::Reading;
                    result = i;
                }
            }
            return result;
        }

        Message *getMessage(size_t index)
        {
            return &_messages[index];
        }

        void markEmpty(size_t index)
        {
            _messages[index].state = Message::Empty;
            _empty.notify_one();
        }

        void markPending(size_t index)
        {
            _messages[index].state = Message::Pending;
            _pending.notify_one();
        }
    };

    class Delivery : public LdpMessageDelivery
    {
    private:
        Mailbox *_mailbox;
        size_t _index;
    public:
        Delivery(Mailbox *mailbox, size_t index) : _mailbox(mailbox), _index(index) {}
        
        void acknowledge() override
        {
            _mailbox->markEmpty(_index);
        }

        void reject(bool requeue = true) override
        {
            if (requeue)
            {
                _mailbox->markPending(_index);
            }
            else
            {
                _mailbox->markEmpty(_index);
            }
        }
    };

    class MailboxSource : public LdpMessageQueueSource
    {
    private:
        Mailbox *_mailbox;
    public:
        MailboxSource(Mailbox *mailbox) : _mailbox(mailbox) {}
        bool poll(const Callback &callback, std::chrono::milliseconds timeout) override
        {
            std::optional<size_t> index = _mailbox->getPendingIndex(timeout);
            if (index)
            {
                Message *message = _mailbox->getMessage(index.value());
                Delivery delivery(_mailbox, index.value());
                callback(message->data.data(), message->size, delivery);
            }
            else
            {
                LDP_DEBUG("MailboxSource::poll: timeout waiting for message");
            }
            return true;
        }
    };

    class MailboxSink : public LdpMessageQueueSink
    {
    private:
        Mailbox *_mailbox;
    public:
        MailboxSink(Mailbox *mailbox) : _mailbox(mailbox) {}
        bool send(const uint8_t *data, size_t size) override
        {
            bool result(false);
            std::optional<size_t> index = _mailbox->getEmptyIndex();
            if (index)
            {
                Message *message = _mailbox->getMessage(index.value());
                if (size <= message->data.size())
                {
                    std::copy(data, data + size, message->data.data());
                    message->size = size;
                    _mailbox->markPending(index.value());
                    result = true;
                }
                else
                {
                    LDP_ERROR("MailboxSink::send: message size exceeds maximum size");
                    _mailbox->markEmpty(index.value());
                }
            }
            else
            {
                LDP_ERROR("MailboxSink::send: mailbox is full");
            }
            return result;
        }
    };

    class MailboxResource : public ldp::MessageQueue
    {
    private:
        Mailbox _mailbox;
    public:
        MailboxResource() = default;
        bool configure(const LdpConfig::Object &config) override
        {
            LdpConfig::ObjectReader reader(config);
            size_t maxCount = reader.getInt("max_count").value_or(10);
            size_t maxSize = reader.getInt("max_size").value_or(1024);
            LDP_DEBUG("MailboxResource::configure: initializing mailbox");
            return _mailbox.initialize(maxCount, maxSize);
        }
        LdpMessageQueueSource *createSource() override
        {
            LDP_DEBUG("MailboxResource::createSource: creating mailbox source");
            return new MailboxSource(&_mailbox);
        }
        LdpMessageQueueSink *createSink() override
        {
            LDP_DEBUG("MailboxResource::createSink: creating mailbox sink");
            return new MailboxSink(&_mailbox);
        }
    };
}

LDP_EXPORT_MESSAGE_QUEUE(mailbox::MailboxResource)