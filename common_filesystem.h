/*
  Copyright (C) 2024-2026  Selwin van Dijk

  This file is part of signalbackup-tools.

  signalbackup-tools is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  signalbackup-tools is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with signalbackup-tools.  If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef COMMON_FILESYSTEM_H_
#define COMMON_FILESYSTEM_H_

#if defined(__has_include) && __has_include("version")
#include <version>
#endif

#include <memory>
#include <filesystem>
#include <string_view>
#include <string>

#include "logger/logger.h"

using std::literals::string_literals::operator""s;

#if defined(_WIN32) || defined(__MINGW64__)
//#define WIN_LONGPATH(...) bepaald::windows_long_file( __VA_ARGS__ )
#define WIN_LONGPATH(...) __VA_ARGS__
#else
#define WIN_LONGPATH(...) __VA_ARGS__
#endif

namespace bepaald
{
  inline bool fileOrDirExists(std::filesystem::path const &path);
  inline bool sameFile(std::string_view path1, std::string_view path2);
  inline bool isDir(std::string_view path);
  inline bool isRegularFile(std::string_view path);
  inline bool createDir(std::string_view path);
  inline bool isEmpty(std::string_view path);
  inline bool clearDirectory(std::string_view path);
  inline uint64_t fileSize(std::string_view path);
  inline std::pair<std::unique_ptr<unsigned char[]>, size_t> readFileFully(std::string_view path);
#if defined(_WIN32) || defined(__MINGW64__)
  inline std::string windows_long_file(std::string const &path);
  inline long long int abs_path_length(std::string const &path);
#endif
}

inline bool bepaald::fileOrDirExists(std::filesystem::path const &path)
{
  std::error_code ec;
  return std::filesystem::exists(path, ec);
}

inline bool bepaald::sameFile(std::string_view path1, std::string_view path2)
{
  std::error_code ec;
  return std::filesystem::equivalent(path1, path2, ec);
}

inline bool bepaald::isDir(std::string_view path)
{
  std::error_code ec;
  return std::filesystem::is_directory(path, ec);
}

inline bool bepaald::isRegularFile(std::string_view path)
{
  std::error_code ec;
  return std::filesystem::is_regular_file(path, ec);
}

inline bool bepaald::createDir(std::string_view path)
{
  std::error_code ec;
  std::filesystem::create_directories(path, ec);
  return !ec;
}

inline bool bepaald::isEmpty(std::string_view path)
{
  std::error_code ec;
  for (auto const &p : std::filesystem::directory_iterator(path))
    if (p.exists(ec))
      return false;
  return true;
}

inline bool bepaald::clearDirectory(std::string_view path)
{
  std::error_code ec;
  for (auto const &p : std::filesystem::directory_iterator(path))
    if (std::filesystem::remove_all(p.path(), ec) == static_cast<std::uintmax_t>(-1))
      return false;
  return true;
}

inline uint64_t bepaald::fileSize(std::string_view path)
{
  std::error_code ec;
  return std::filesystem::file_size(std::filesystem::path(path), ec);
}

inline std::pair<std::unique_ptr<unsigned char[]>, size_t> bepaald::readFileFully(std::string_view path)
{
  size_t size = fileSize(path);
  std::ifstream ifs(path.data(), std::ios_base::in | std::ios_base::binary);
  if (!ifs.is_open()) [[unlikely]]
  {
    Logger::error("Failed to open file at path: '", path, "'");
    return {nullptr, 0};
  }

  std::pair<std::unique_ptr<unsigned char[]>, size_t> res(new unsigned char[size], size);
  if (!ifs.read(reinterpret_cast<char *>(res.first.get()), res.second) ||
      ifs.gcount() != static_cast<std::streamsize>(res.second)) [[unlikely]]
  {
    Logger::error("Failed to read data from path: '", path, "'");
    return {nullptr, 0};
  }
  return res;
}

#if defined(_WIN32) || defined(__MINGW64__)
inline std::string bepaald::windows_long_file(std::string const &path)
{
  //Logger::message("WINDOWS_LONG_PATH: input \"", path, "\"");

  std::error_code ec;
  auto abs_path = std::filesystem::absolute(path, ec);
  if (ec)
  {
    Logger::error("Failed to get an absolute path for '", path, "'");
    return path;
  }

  //Logger::message("WINDOWS_LONG_PATH: output \"", "\\\\?\\" + abs_path.string(), "\"");

  // prepend windows magic long path prefix:
  return R"(\\?\)" + abs_path.string();
}
#endif

#if defined(_WIN32) || defined(__MINGW64__)
inline long long int bepaald::abs_path_length(std::string const &path)
{
  //Logger::message("WINDOWS_LONG_PATH: input \"", path, "\"");

  std::error_code ec;
  auto abs_path = std::filesystem::absolute(path, ec);
  if (ec)
  {
    Logger::error("Failed to get an absolute path for '", path, "'");
    return -1;
  }

  //Logger::message("WINDOWS_PATH_LENGTH: \"", abs_path.string(), "\", ", abs_path.string().size());

  return abs_path.string().size();
}
#endif

#endif
