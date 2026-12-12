#pragma once

#include <Preferences.h>
#include <Save.h>

class NvsSnapshots final : public pq::SnapshotStorage {
public:
    bool begin() { return preferences_.begin("pq-companion-v1"); }

    pq::ReadResult read(unsigned slot, std::vector<std::uint8_t>& bytes) override {
        const char* key = slot == 0 ? "snapshot-a" : "snapshot-b";
        if (!preferences_.isKey(key)) return pq::ReadResult::Missing;

        const auto size = preferences_.getBytesLength(key);
        if (size == 0 || size > 4096) return pq::ReadResult::Error;
        bytes.resize(size);
        if (preferences_.getBytes(key, bytes.data(), size) != size) return pq::ReadResult::Error;
        return pq::ReadResult::Ok;
    }

    bool write(unsigned slot, const std::vector<std::uint8_t>& bytes) override {
        const char* key = slot == 0 ? "snapshot-a" : "snapshot-b";
        return preferences_.putBytes(key, bytes.data(), bytes.size()) == bytes.size();
    }

private:
    Preferences preferences_;
};
