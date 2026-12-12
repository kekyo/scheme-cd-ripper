#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

#include "../src/cdrip/internal.h"

namespace {

auto expect_true = [](bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "assert_true failed: " << message << "\n";
        std::exit(1);
    }
};

auto expect_eq = [](const std::string& expected, const std::string& actual, const std::string& message) {
    if (expected != actual) {
        std::cerr << "assert_eq failed: " << message << "\n";
        std::cerr << "  expected: " << expected << "\n";
        std::cerr << "  actual:   " << actual << "\n";
        std::exit(1);
    }
};

std::string read_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

void touch(const std::filesystem::path& path) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << "x";
}

auto test_content_uses_extinf = []() {
    const std::vector<cdrip::detail::PlaylistEntry> entries{
        {"/a/01.flac", 125, "Artist", "First"},
        {"/a/02.flac", 61, "", "Second"},
    };
    expect_eq(
        "#EXTM3U\n#EXTINF:125,Artist - First\n01.flac\n#EXTINF:61,Second\n02.flac\n",
        cdrip::detail::build_playlist_content(entries, {"01.flac", "02.flac"}),
        "playlist content");
};

auto test_single_directory_album = []() {
    const auto root = std::filesystem::temp_directory_path() /
        ("cdrip-test-playlist-" + std::to_string(getpid()));
    std::filesystem::remove_all(root);
    const auto album_dir = root / "Album";
    touch(album_dir / "01_One.flac");
    touch(album_dir / "02_Two.flac");

    cdrip::detail::OutputPermissions permissions{0640, 0750, true};
    std::string path;
    std::string err;
    expect_true(cdrip::detail::write_album_playlist(
        {{(album_dir / "01_One.flac").string(), 10, "A", "One"},
         {(album_dir / "02_Two.flac").string(), 20, "A", "Two"}},
        "My: Album", &permissions, path, err), "write playlist: " + err);
    expect_eq((album_dir / "My_ Album.m3u").string(), path, "playlist path in album directory");
    expect_eq("#EXTM3U\n#EXTINF:10,A - One\n01_One.flac\n#EXTINF:20,A - Two\n02_Two.flac\n",
        read_file(path), "single-directory playlist");
    struct stat st{};
    expect_true(stat(path.c_str(), &st) == 0 && (st.st_mode & 0777) == 0640, "playlist permissions");
    std::filesystem::remove_all(root);
};

auto test_multi_directory_album = []() {
    const auto root = std::filesystem::temp_directory_path() /
        ("cdrip-test-playlist-multi-" + std::to_string(getpid()));
    std::filesystem::remove_all(root);
    touch(root / "Album" / "1" / "01.flac");
    touch(root / "Album" / "2" / "01.flac");

    std::string path;
    std::string err;
    expect_true(cdrip::detail::write_album_playlist(
        {{(root / "Album" / "1" / "01.flac").string(), 1, "", "X"},
         {(root / "Album" / "2" / "01.flac").string(), 2, "", "Y"}},
        "", nullptr, path, err), "write playlist: " + err);
    expect_eq((root / "Album" / "playlist.m3u").string(), path, "playlist in common directory");
    expect_eq("#EXTM3U\n#EXTINF:1,X\n1/01.flac\n#EXTINF:2,Y\n2/01.flac\n",
        read_file(path), "relative paths across directories");
    std::filesystem::remove_all(root);
};

}

int main() {
    test_content_uses_extinf();
    test_single_directory_album();
    test_multi_directory_album();
    return 0;
}
