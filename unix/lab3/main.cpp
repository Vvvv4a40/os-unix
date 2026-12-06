#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <system_error>
#include <tuple>
#include <vector>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;

[[noreturn]] void file_error(const fs::path& path, int error = errno)
{
    throw std::system_error(error, std::generic_category(), path.string());
}

class File {
public:
    explicit File(const fs::path& path) : path_(path)
    {
        const int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
        if (fd == -1)
            file_error(path);

        auto* stream = fdopen(fd, "rb");
        if (!stream) {
            const int error = errno;
            close(fd);
            file_error(path, error);
        }
        stream_.reset(stream);

        if (fstat(fd, &info) == -1)
            file_error(path);
        if (!S_ISREG(info.st_mode))
            throw std::runtime_error(path.string() + ": not a regular file");
    }

    template <std::size_t N>
    std::size_t read(std::array<unsigned char, N>& buffer)
    {
        const auto count = std::fread(buffer.data(), 1, buffer.size(), stream_.get());
        if (std::ferror(stream_.get()))
            file_error(path_);
        return count;
    }

    void rewind()
    {
        if (std::fseek(stream_.get(), 0, SEEK_SET) != 0)
            file_error(path_);
    }

    struct stat info {};

private:
    struct CloseStream {
        void operator()(std::FILE* stream) const { std::fclose(stream); }
    };

    fs::path path_;
    std::unique_ptr<std::FILE, CloseStream> stream_;
};

std::uint64_t content_hash(File& file)
{
    std::uint64_t hash = 14695981039346656037ULL;
    std::array<unsigned char, 65536> bytes;

    while (const auto count = file.read(bytes)) {
        for (std::size_t i = 0; i < count; ++i) {
            hash ^= bytes[i];
            hash *= 1099511628211ULL;
        }
    }
    return hash;
}

bool same_content(File& first, File& second)
{
    first.rewind();
    second.rewind();
    std::array<unsigned char, 65536> left, right;

    for (;;) {
        const auto count = first.read(left);
        if (count != second.read(right) ||
            !std::equal(left.begin(), left.begin() + count, right.begin()))
            return false;
        if (count == 0)
            return true;
    }
}

bool same_inode(const struct stat& first, const struct stat& second)
{
    return first.st_dev == second.st_dev && first.st_ino == second.st_ino;
}

bool matches_file(const fs::path& path, const struct stat& expected)
{
    struct stat current {};
    if (lstat(path.c_str(), &current) == -1)
        file_error(path);
    return S_ISREG(current.st_mode) && same_inode(current, expected) &&
           current.st_size == expected.st_size &&
           current.st_mtim.tv_sec == expected.st_mtim.tv_sec &&
           current.st_mtim.tv_nsec == expected.st_mtim.tv_nsec;
}

void replace_with_link(const fs::path& kept, const fs::path& duplicate,
                       const struct stat& kept_info, const struct stat& duplicate_info)
{
    auto directory = (duplicate.parent_path() / ".dedup-XXXXXX").string();
    if (!mkdtemp(directory.data()))
        file_error(directory);
    const auto link = fs::path(directory) / "link";

    try {
        fs::create_hard_link(kept, link);
        if (!matches_file(link, kept_info) || !matches_file(duplicate, duplicate_info))
            throw std::runtime_error("File changed during scan: " + duplicate.string());

        // The original name stays in place until the replacement link is ready.
        fs::rename(link, duplicate);
    } catch (...) {
        std::error_code ignored;
        fs::remove(link, ignored);
        fs::remove(directory, ignored);
        throw;
    }
    fs::remove(directory);
}

int deduplicate(const fs::path& root)
{
    if (!fs::is_directory(fs::symlink_status(root)))
        throw std::runtime_error(root.string() + ": expected a directory");

    std::vector<fs::path> paths;
    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        if (fs::is_regular_file(entry.symlink_status()))
            paths.push_back(entry.path());
    }
    std::sort(paths.begin(), paths.end());

    using Key = std::tuple<dev_t, off_t, std::uint64_t>;
    std::map<Key, std::vector<fs::path>> seen;
    std::size_t replaced = 0;
    bool failed = false;

    for (const auto& path : paths) {
        try {
            File file(path);
            auto& candidates = seen[{file.info.st_dev, file.info.st_size, content_hash(file)}];
            bool duplicate = false;
            for (const auto& candidate : candidates) {
                File kept(candidate);
                if (same_inode(kept.info, file.info)) {
                    duplicate = true;
                    break;
                }
                if (same_content(kept, file)) {
                    replace_with_link(candidate, path, kept.info, file.info);
                    std::cout << path << " -> " << candidate << '\n';
                    ++replaced;
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate)
                candidates.push_back(path);
        } catch (const std::exception& error) {
            std::cerr << "dedup: " << error.what() << '\n';
            failed = true;
        }
    }
    std::cout << "Files scanned: " << paths.size() << ", links created: " << replaced << '\n';
    return failed ? 1 : 0;
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Usage: dedup DIRECTORY\n";
        return 2;
    }

    try {
        return deduplicate(argv[1]);
    } catch (const std::exception& error) {
        std::cerr << "dedup: " << error.what() << '\n';
        return 1;
    }
}
