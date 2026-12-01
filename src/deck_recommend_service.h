#pragma once

#include "config.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <semaphore>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <sekai_deck_recommend/native.h>

class RequestError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class DeckRecommendService {
public:
    explicit DeckRecommendService(Settings settings);

    nlohmann::json recommend(const std::string& requestBody);
    void reload(Server server);

private:
    // 谱面按 {歌曲}_{难度} 缓存，空指针表示没有这份谱面
    struct ChartCache {
        std::mutex mutex;
        std::map<std::string, std::shared_ptr<const std::string>> charts;
    };

    struct State {
        std::shared_ptr<const sekai_deck_recommend::NativeEngine> engine;
        std::array<std::uint64_t, 3> generations{};
        std::array<std::string, 3> masterdataIdentities;
        std::array<std::string, 3> musicmetaIdentities;
        std::array<std::string, 3> musicmetaLocations;   // 实际读到的 music_metas.json
        std::array<std::string, 3> musicmetaStamps;      // 本地文件的修改时间和大小，远程为空
        std::array<std::string, 3> chartDirectories;     // 有 rules.pb 时为谱面所在目录
        std::array<std::shared_ptr<ChartCache>, 3> charts;
    };

    std::shared_ptr<const State> stateFor(Server server);
    std::shared_ptr<const std::string> chartFor(
        const State& state,
        Server server,
        int musicId,
        const std::string& musicDiff
    ) const;
    nlohmann::json buildOptions(
        nlohmann::json& request,
        Server server,
        const std::string& liveType,
        const std::string& target
    ) const;
    nlohmann::json buildResponse(nlohmann::json result, const std::string& target) const;

    Settings settings;
    std::counting_semaphore<> slots;
    std::shared_ptr<const State> loadState() const;
    void storeState(std::shared_ptr<const State> next);

    std::atomic<std::uint64_t> nextGeneration = 0;
    std::array<std::atomic<std::uint64_t>, 3> desiredGenerations;
    std::shared_ptr<const State> state;
    mutable std::mutex stateMutex;
    std::mutex loadMutex;
};
