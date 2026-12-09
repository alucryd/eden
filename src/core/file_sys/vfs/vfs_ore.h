// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <mutex>
#include <string>

#include "core/file_sys/vfs/vfs.h"

struct smelt_ingot;

namespace FileSys {

/**
 * Read-only view of the game an ORE (oxyromon's ROM format) holds, an XCI or an NSP, read
 * through libsmelt. It goes by the name of the file the ORE was written from, so that what
 * dispatches on extensions takes it for that file, and by the .ore's path on the host.
 */
class OreVfsFile : public VfsFile {
public:
    /// The game the .ore at `path`, opened as `file`, holds; nullptr if libsmelt cannot open it
    static VirtualFile Open(VirtualFile file, const std::string& path);

    ~OreVfsFile() override;

    std::string GetName() const override;
    std::string GetFullPath() const override;
    std::size_t GetSize() const override;
    bool Resize(std::size_t new_size) override;
    VirtualDir GetContainingDirectory() const override;
    bool IsWritable() const override;
    bool IsReadable() const override;
    std::size_t Read(u8* data, std::size_t length, std::size_t offset) const override;
    std::size_t Write(const u8* data, std::size_t length, std::size_t offset) override;
    bool Rename(std::string_view new_name) override;

private:
    OreVfsFile(VirtualFile file, smelt_ingot* ingot, u64 size, std::string name);

    VirtualFile file;
    smelt_ingot* ingot;
    u64 size;
    std::string name;
    // libsmelt reads an ingot from one thread at a time
    mutable std::mutex read_mutex;
};

} // namespace FileSys
