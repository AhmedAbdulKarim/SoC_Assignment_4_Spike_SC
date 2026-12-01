#ifndef SPIKE_BRIDGE_H
#define SPIKE_BRIDGE_H

#include <cstdint>
#include <string>
#include <vector>

using time_ns_fn_t = uint64_t (*)();

class SpikeBridge {
public:
    SpikeBridge(const std::vector<std::string>& htif_args,
                const std::string& dc_cfg,
                const std::string& log_path,
                time_ns_fn_t time_cb);
    ~SpikeBridge();

    void start();
    bool step_one();
    int finish();
    void print_cache_stats();

private:
    struct Impl;
    Impl* impl;
};

#endif
