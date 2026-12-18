#include <Backend/ThumbnailLoader.h>
#include <CZ/AK/AKPicture.h>
#include <CZ/Core/CZEventSource.h>
#include <sys/eventfd.h>
#include <unistd.h>

using namespace CZ;
namespace fs = std::filesystem;

static sk_sp<SkImage> Decode(const fs::path &path, SkISize pixels) noexcept
{
    const SkBitmap bitmap { AKPicture::DecodeFile(path, [pixels](SkISize size){ return AKPicture::Covering(size, pixels); }) };

    if (bitmap.empty())
        return nullptr;

    return bitmap.asImage();
}

ThumbnailLoader::ThumbnailLoader() noexcept
{
    m_eventFd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);

    if (m_eventFd < 0)
        return; // Decoded right away instead

    m_source = CZEventSource::Make(m_eventFd, EPOLLIN, CZOwn::Borrow, [this](int fd, UInt32, CZEventSource*){
        eventfd_t value;
        eventfd_read(fd, &value);
        deliver();
    });

    m_thread = std::thread([this]{ run(); });
}

ThumbnailLoader::~ThumbnailLoader() noexcept
{
    {
        std::lock_guard lock { m_mutex };
        m_quit = true;
    }

    m_cv.notify_all();

    if (m_thread.joinable())
        m_thread.join();

    // The source first (it borrows the fd), then the fd
    m_source.reset();

    if (m_eventFd >= 0)
        close(m_eventFd);
}

sk_sp<SkImage> ThumbnailLoader::load(const fs::path &path, SkISize pixels, Callback done) noexcept
{
    // Edited (another time): another picture
    std::error_code ec;
    const auto time { fs::last_write_time(path, ec) };
    const std::string key { path.string() + '@' + std::to_string(ec ? 0 : time.time_since_epoch().count()) + '@' +
                            std::to_string(pixels.width()) + 'x' + std::to_string(pixels.height()) };

    if (auto it { m_cache.find(key) }; it != m_cache.end())
        return it->second;

    if (m_eventFd < 0)
    {
        auto image { Decode(path, pixels) };
        m_cache[key] = image;
        return image;
    }

    auto &waiting { m_waiting[key] };
    waiting.push_back(std::move(done));

    // Already asked for
    if (waiting.size() > 1)
        return nullptr;

    auto request { std::make_shared<Request>() };
    request->key = key;
    request->path = path;
    request->pixels = pixels;

    {
        std::lock_guard lock { m_mutex };
        m_pending.push_back(request);
    }

    m_cv.notify_one();
    return nullptr;
}

void ThumbnailLoader::run() noexcept
{
    while (true)
    {
        std::shared_ptr<Request> request;

        {
            std::unique_lock lock { m_mutex };
            m_cv.wait(lock, [this]{ return m_quit || !m_pending.empty(); });

            if (m_quit)
                return;

            request = m_pending.front();
            m_pending.pop_front();
        }

        request->image = Decode(request->path, request->pixels);

        {
            std::lock_guard lock { m_mutex };
            m_finished.push_back(request);
        }

        eventfd_write(m_eventFd, 1);
    }
}

void ThumbnailLoader::deliver() noexcept
{
    std::deque<std::shared_ptr<Request>> finished;

    {
        std::lock_guard lock { m_mutex };
        finished.swap(m_finished);
    }

    for (auto &request : finished)
    {
        m_cache[request->key] = request->image;
        auto node { m_waiting.extract(request->key) };

        if (!node.empty())
            for (auto &done : node.mapped())
                if (done)
                    done(request->image);
    }
}
