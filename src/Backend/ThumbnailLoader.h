#ifndef THUMBNAILLOADER_H
#define THUMBNAILLOADER_H

#include <CZ/skia/core/SkImage.h>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace CZ { class CZEventSource; }

/**
 * @brief Small versions of pictures (the Wallpaper pane's thumbnails), decoded on a worker thread
 *        so big pictures never block the window, and kept for the next time.
 *
 * The results are handed to their callbacks on the main thread (from the event loop).
 */
class ThumbnailLoader final
{
public:
    /// Requires the CZCore (the results are received through its event loop).
    ThumbnailLoader() noexcept;
    ~ThumbnailLoader() noexcept;

    /// A thumbnail, or nullptr if the picture can't be read.
    using Callback = std::function<void(sk_sp<SkImage> image)>;

    /**
     * @brief @p path decoded at least @p pixels large (covering it, never larger than it is).
     *
     * @return The thumbnail if it was made already (@p done is then never called). Otherwise
     *         nullptr, and @p done gets it later.
     */
    sk_sp<SkImage> load(const std::filesystem::path &path, SkISize pixels, Callback done) noexcept;

private:
    struct Request
    {
        std::string key;
        std::filesystem::path path;
        SkISize pixels;
        sk_sp<SkImage> image; // Result
    };

    void run() noexcept;
    void deliver() noexcept;

    std::unordered_map<std::string, sk_sp<SkImage>> m_cache;   // Made, or nullptr (unreadable)
    std::unordered_map<std::string, std::vector<Callback>> m_waiting;

    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<std::shared_ptr<Request>> m_pending, m_finished;
    bool m_quit { false };
    int m_eventFd { -1 };
    std::shared_ptr<CZ::CZEventSource> m_source;
    std::thread m_thread;
};

#endif // THUMBNAILLOADER_H
