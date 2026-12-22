#ifndef STORAGE_H
#define STORAGE_H

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Append-only log of the queries that changed the database. Replaying it
// rebuilds the same database, because every query is deterministic.
//
// File: a header line, then records of [length][checksum][query text].
// Failures throw std::runtime_error or std::system_error.
class Storage
{
public:
    // Opens or creates the log and calls replay for each stored query. A
    // half-written record at the end, left by a crash, is cut off.
    Storage(const std::filesystem::path& file, const std::function<void(const std::string&)>& replay);

    // When this returns, the query is on disk.
    void append(const std::string& query);

    // Replaces the whole log with these queries. A crash at any moment
    // leaves either the old log or the new one, never a mixture.
    void rewrite(const std::vector<std::string>& queries);

    // True once the log has grown well past its size after the last rewrite.
    bool shouldRewrite() const;

private:
    struct CloseFile
    {
        void operator()(std::FILE* file) const { std::fclose(file); }
    };
    using File = std::unique_ptr<std::FILE, CloseFile>;

    std::filesystem::path path;
    File log;
    std::uintmax_t logBytes = 0;
    std::uintmax_t bytesAfterRewrite = 0;

    static void writeRecord(std::FILE* file, const std::string& query);
    static void flushToDisk(std::FILE* file);
    void openForAppend();
};

#endif
