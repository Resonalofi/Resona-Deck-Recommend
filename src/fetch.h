#pragma once

#include "config.h"

#include <optional>
#include <string>

std::string fetchWithFallback(const FetchSource& source, const std::string& name);

// 本地路径或 http(s) URL。文件不存在、HTTP 404 时返回空，其他失败抛异常
std::optional<std::string> fetchFile(const std::string& location, int timeoutSeconds = 60);

// musicmeta 位置填的是 music_metas.json 本身或它所在的目录，返回目录（不带结尾的 /）
std::string musicmetaDirectory(const std::string& location);
