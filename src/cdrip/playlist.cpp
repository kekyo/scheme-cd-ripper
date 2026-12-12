// Scheme CD music/sound ripper
// Copyright (c) Kouji Matsui. (@kekyo@mi.kekyo.net)
// Under MIT.
// https://github.com/kekyo/scheme-cd-ripper

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include <gio/gio.h>
#include <unistd.h>

#include "format_value.h"
#include "internal.h"

namespace {

using FilePtr = std::unique_ptr<GFile, decltype(&g_object_unref)>;

FilePtr make_file(
    const std::string& path) {

    GFile* file = path.find("://") != std::string::npos
        ? g_file_new_for_uri(path.c_str())
        : g_file_new_for_path(path.c_str());
    return FilePtr(file, &g_object_unref);
}

std::string take_gchar(
    char* value) {

    std::string out = value ? value : "";
    g_free(value);
    return out;
}

// Destination string in the same style (local path or URI) as the track paths.
std::string file_location(
    GFile* file,
    bool as_uri) {

    return take_gchar(as_uri ? g_file_get_uri(file) : g_file_get_path(file));
}

}

namespace cdrip::detail {

std::string build_playlist_content(
    const std::vector<PlaylistEntry>& entries,
    const std::vector<std::string>& relative_paths) {

    std::string out = "#EXTM3U\n";
    for (size_t i = 0; i < entries.size() && i < relative_paths.size(); ++i) {
        const auto& entry = entries[i];
        std::string label = entry.title;
        if (!entry.artist.empty() && !label.empty()) label = entry.artist + " - " + label;
        else if (label.empty()) label = entry.artist;
        out += "#EXTINF:" + std::to_string(entry.seconds) + "," + format_truncate_on_newline(label) + "\n";
        out += relative_paths[i] + "\n";
    }
    return out;
}

bool write_album_playlist(
    const std::vector<PlaylistEntry>& entries,
    const std::string& album,
    const OutputPermissions* output_permissions,
    std::string& out_playlist_path,
    std::string& err) {

    err.clear();
    out_playlist_path.clear();
    if (entries.empty()) {
        err = "No tracks to write into the playlist";
        return false;
    }

    std::vector<FilePtr> files;
    files.reserve(entries.size());
    for (const auto& entry : entries) files.push_back(make_file(entry.path));

    // Place the playlist in the deepest directory containing every track.
    FilePtr dir(g_file_get_parent(files.front().get()), &g_object_unref);
    while (dir) {
        bool contains_all = true;
        for (const auto& file : files) {
            if (!g_file_has_prefix(file.get(), dir.get())) {
                contains_all = false;
                break;
            }
        }
        if (contains_all) break;
        dir.reset(g_file_get_parent(dir.get()));
    }
    if (!dir) {
        err = "Tracks do not share a common directory";
        return false;
    }

    std::vector<std::string> relative_paths;
    relative_paths.reserve(files.size());
    for (const auto& file : files) {
        relative_paths.push_back(take_gchar(g_file_get_relative_path(dir.get(), file.get())));
    }

    std::string name = format_safe_string(album);
    while (!name.empty() && name.front() == '.') name.erase(name.begin());
    if (name.empty()) name = "playlist";
    name += ".m3u";

    FilePtr playlist_file(g_file_get_child(dir.get(), name.c_str()), &g_object_unref);
    const bool as_uri = entries.front().path.find("://") != std::string::npos;
    const std::string destination = file_location(playlist_file.get(), as_uri);
    if (destination.empty()) {
        err = "Failed to determine playlist path";
        return false;
    }

    GError* gerr = nullptr;
    gchar* temp_path_c = nullptr;
    const int temp_fd = g_file_open_tmp("cdripXXXXXX.m3u", &temp_path_c, &gerr);
    if (temp_fd == -1) {
        err = std::string("Failed to create temporary file: ") + (gerr ? gerr->message : "unknown");
        g_clear_error(&gerr);
        return false;
    }
    close(temp_fd);
    const std::string temp_path = take_gchar(temp_path_c);

    {
        std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
        out << build_playlist_content(entries, relative_paths);
        if (!out) {
            std::error_code ec;
            std::filesystem::remove(temp_path, ec);
            err = "Failed to write temporary playlist " + temp_path;
            return false;
        }
    }

    const bool published = publish_local_file_to_destination(temp_path, destination, output_permissions, err);
    std::error_code ec;
    std::filesystem::remove(temp_path, ec);
    if (!published) return false;
    out_playlist_path = destination;
    return true;
}

}  // namespace cdrip::detail
