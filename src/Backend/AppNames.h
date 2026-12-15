#ifndef APPNAMES_H
#define APPNAMES_H

#include <string>

/// The name of the app @p appId (its desktop entry's Name), @p appId itself if it has no entry.
std::string AppName(const std::string &appId) noexcept;

#endif // APPNAMES_H
