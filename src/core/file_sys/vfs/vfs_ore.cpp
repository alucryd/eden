// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <vector>

#include <smelt.h>

#include "common/logging.h"
#include "core/file_sys/vfs/vfs_ore.h"

namespace FileSys {

VirtualFile OreVfsFile::Open(VirtualFile file, const std::string& path) {
    smelt_ingot* ingot = nullptr;
    u64 size = 0;
    if (smelt_open(path.c_str(), nullptr, &ingot) != SMELT_OK ||
        smelt_logical_size(ingot, &size) != SMELT_OK) {
        LOG_ERROR(Service_FS, "ORE {}: {}", path, smelt_last_error());
        smelt_close(ingot);
        return nullptr;
    }

    // The name of the file it was written from, its own when it names none
    std::string name = file->GetName();
    // Asked with no buffer, libsmelt answers the size it needs
    std::size_t length = 0;
    if (smelt_file_name(ingot, nullptr, &length) == SMELT_ERR_BUFFER_TOO_SMALL && length > 0) {
        std::vector<char> buffer(length);
        if (smelt_file_name(ingot, buffer.data(), &length) == SMELT_OK) {
            name = buffer.data();
        }
    }

    return std::shared_ptr<OreVfsFile>(new OreVfsFile(std::move(file), ingot, size, std::move(name)));
}

OreVfsFile::OreVfsFile(VirtualFile file_, smelt_ingot* ingot_, u64 size_, std::string name_)
    : file{std::move(file_)}, ingot{ingot_}, size{size_}, name{std::move(name_)} {}

OreVfsFile::~OreVfsFile() {
    smelt_close(ingot);
}

std::string OreVfsFile::GetName() const {
    return name;
}

std::string OreVfsFile::GetFullPath() const {
    return file->GetFullPath();
}

std::size_t OreVfsFile::GetSize() const {
    return size;
}

bool OreVfsFile::Resize(std::size_t new_size) {
    return false;
}

VirtualDir OreVfsFile::GetContainingDirectory() const {
    return file->GetContainingDirectory();
}

bool OreVfsFile::IsWritable() const {
    return false;
}

bool OreVfsFile::IsReadable() const {
    return true;
}

std::size_t OreVfsFile::Read(u8* data, std::size_t length, std::size_t offset) const {
    // A read running past the end returns what is there
    if (offset >= size) {
        return 0;
    }
    length = static_cast<std::size_t>(std::min<u64>(length, size - offset));

    std::scoped_lock lock{read_mutex};
    if (smelt_read(ingot, offset, data, length) != SMELT_OK) {
        LOG_ERROR(Service_FS, "ORE {}: {}", file->GetFullPath(), smelt_last_error());
        return 0;
    }
    return length;
}

std::size_t OreVfsFile::Write(const u8* data, std::size_t length, std::size_t offset) {
    return 0;
}

bool OreVfsFile::Rename(std::string_view new_name) {
    return false;
}

} // namespace FileSys
