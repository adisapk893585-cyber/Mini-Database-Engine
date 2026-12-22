#include "Storage.h"

#include <array>
#include <cerrno>
#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

using namespace std;
namespace fs = std::filesystem;

namespace
{

const string header = "MINIDB1\n";
constexpr uint32_t maxQueryBytes = 16 * 1024 * 1024;
constexpr uintmax_t minRewriteBytes = 1024 * 1024;

[[noreturn]] void fail(const string& what)
{
    throw system_error(errno, generic_category(), what);
}

uint32_t crc32(const string& data)
{
    static const auto table = []
    {
        array<uint32_t, 256> t{};

        for(uint32_t i = 0; i < 256; i++)
        {
            uint32_t c = i;

            for(int k = 0; k < 8; k++)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;

            t[i] = c;
        }

        return t;
    }();

    uint32_t c = ~0u;

    for(char ch : data)
        c = table[(c ^ static_cast<unsigned char>(ch)) & 255] ^ (c >> 8);

    return ~c;
}

// Fixed byte order, so the file does not depend on the machine
string encode(uint32_t n)
{
    string bytes;

    for(int shift = 0; shift < 32; shift += 8)
        bytes += static_cast<char>(n >> shift & 255);

    return bytes;
}

bool read(FILE* file, string& out, size_t size)
{
    out.resize(size);
    return fread(out.data(), 1, size, file) == size;
}

bool readNumber(FILE* file, uint32_t& n)
{
    string bytes;

    if(!read(file, bytes, 4))
        return false;

    n = 0;

    for(int i = 3; i >= 0; i--)
        n = n << 8 | static_cast<unsigned char>(bytes[static_cast<size_t>(i)]);

    return true;
}

// Makes a rename itself survive a power cut
void flushFolder(const fs::path& file)
{
#ifndef _WIN32
    fs::path folder = file.has_parent_path() ? file.parent_path() : ".";
    int fd = open(folder.c_str(), O_RDONLY);

    if(fd < 0)
        fail("open folder");

    int result = fsync(fd);
    close(fd);

    if(result != 0)
        fail("flush folder");
#else
    (void)file;
#endif
}

}

Storage::Lock::Lock(const fs::path& file)
{
    const string name = file.string() + ".lock";

#ifdef _WIN32
    // Opening without sharing fails while another program has it open
    if(_sopen_s(&handle, name.c_str(), _O_CREAT | _O_RDWR, _SH_DENYRW, _S_IREAD | _S_IWRITE) != 0)
    {
        if(errno == EACCES)
            throw runtime_error(file.string() + " is already open in another program");

        fail("create " + name);
    }
#else
    handle = open(name.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0644);

    if(handle < 0)
        fail("create " + name);

    if(flock(handle, LOCK_EX | LOCK_NB) != 0)
    {
        close(handle);
        throw runtime_error(file.string() + " is already open in another program");
    }
#endif
}

Storage::Lock::~Lock()
{
#ifdef _WIN32
    _close(handle);
#else
    close(handle);
#endif
}

Storage::Storage(const fs::path& file, const function<void(const string&)>& replay) : lock(file), path(file)
{
    if(!fs::exists(path))
    {
        rewrite({});
        return;
    }

    File input(fopen(path.string().c_str(), "rb"));

    if(!input)
        fail("open " + path.string());

    string text;

    if(!read(input.get(), text, header.size()) || text != header)
        throw runtime_error(path.string() + " is not a MiniDB file");

    uint32_t length, checksum;
    logBytes = header.size();

    while(readNumber(input.get(), length) && readNumber(input.get(), checksum) &&
          length <= maxQueryBytes && read(input.get(), text, length) && crc32(text) == checksum)
    {
        replay(text);
        logBytes += 8 + length;
    }

    if(ferror(input.get()))
        fail("read " + path.string());

    input.reset();

    // Whatever follows the last good record was never confirmed to the user
    if(fs::file_size(path) != logBytes)
        fs::resize_file(path, logBytes);

    bytesAfterRewrite = logBytes;
    openForAppend();
}

void Storage::openForAppend()
{
    log.reset(fopen(path.string().c_str(), "ab"));

    if(!log)
        fail("open " + path.string());
}

void Storage::writeRecord(FILE* file, const string& query)
{
    string record = encode(static_cast<uint32_t>(query.size())) + encode(crc32(query)) + query;

    if(fwrite(record.data(), 1, record.size(), file) != record.size())
        fail("write log");
}

void Storage::flushToDisk(FILE* file)
{
    // fflush hands the data to the operating system; the second call makes
    // the operating system hand it to the disk.
    if(fflush(file) != 0)
        fail("write log");

#ifdef _WIN32
    if(_commit(_fileno(file)) != 0)
#else
    if(fsync(fileno(file)) != 0)
#endif
        fail("flush log");
}

void Storage::append(const string& query)
{
    if(query.size() > maxQueryBytes)
        throw runtime_error("Query too long to store");

    writeRecord(log.get(), query);
    flushToDisk(log.get());
    logBytes += 8 + query.size();
}

void Storage::rewrite(const vector<string>& queries)
{
    fs::path temporary = path;
    temporary += ".tmp";

    File file(fopen(temporary.string().c_str(), "wb"));

    if(!file)
        fail("create " + temporary.string());

    if(fwrite(header.data(), 1, header.size(), file.get()) != header.size())
        fail("write log");

    logBytes = header.size();

    for(const string& query : queries)
    {
        writeRecord(file.get(), query);
        logBytes += 8 + query.size();
    }

    flushToDisk(file.get());
    file.reset();
    log.reset();        // Windows cannot replace an open file

    fs::rename(temporary, path);
    flushFolder(path);

    bytesAfterRewrite = logBytes;
    openForAppend();
}

bool Storage::shouldRewrite() const
{
    return logBytes > minRewriteBytes && logBytes > 2 * bytesAfterRewrite;
}
