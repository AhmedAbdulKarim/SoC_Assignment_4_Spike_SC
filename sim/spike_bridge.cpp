#include "spike_bridge.h"

#include <riscv/sim.h>
#include <riscv/cachesim.h>
#include <riscv/cfg.h>
#include <riscv/mmu.h>

#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

struct SpikeBridge::Impl {
    cfg_t cfg;
    std::vector<std::pair<reg_t, abstract_mem_t*>> mems;
    std::unique_ptr<sim_t> sim;
    std::unique_ptr<dcache_sim_t> dc;
    FILE* log_fp = nullptr;

    ~Impl() {
        sim.reset();
        dc.reset();
        if (log_fp) {
            fclose(log_fp);
            log_fp = nullptr;
        }
        for (auto& m : mems) {
            delete m.second;
        }
    }
};

SpikeBridge::SpikeBridge(const std::vector<std::string>& htif_args,
                         const std::string& dc_cfg,
                         const std::string& log_path,
                         time_ns_fn_t time_cb)
    : impl(new Impl())
{
    for (const auto& mc : impl->cfg.mem_layout) {
        impl->mems.push_back(std::make_pair(mc.get_base(), new mem_t(mc.get_size())));
    }

    std::vector<device_factory_sargs_t> plugin_device_factories;
    std::optional<debug_module_config_t> dm_config = debug_module_config_t();

    impl->sim = std::make_unique<sim_t>(
        &impl->cfg,
        false,                      // halted
        impl->mems,
        plugin_device_factories,
        false,                      // dtb_discovery
        htif_args,
        dm_config,
        nullptr,                    // log_path
        true,                       // dtb_enabled
        nullptr,                    // dtb_file
        false,                      // socket_enabled
        nullptr,                    // cmd_file
        std::nullopt                // instruction_limit
    );

    impl->log_fp = fopen(log_path.c_str(), "w");
    if (!impl->log_fp) {
        throw std::runtime_error("Failed to open cache miss log file: " + log_path);
    }

    impl->dc = std::make_unique<dcache_sim_t>(dc_cfg.c_str(), "D$");
    impl->dc->set_miss_logger(impl->log_fp, time_cb);

    for (size_t i = 0; i < impl->cfg.nprocs(); i++) {
        impl->sim->get_core(i)->get_mmu()->register_memtracer(impl->dc.get());
    }
}

SpikeBridge::~SpikeBridge() {
    delete impl;
}

void SpikeBridge::start() {
    impl->sim->begin_step();
}

bool SpikeBridge::step_one() {
    return impl->sim->step_once();
}

int SpikeBridge::finish() {
    int rc = impl->sim->finish_step();
    if (impl->log_fp) {
        fflush(impl->log_fp);
    }
    return rc;
}

void SpikeBridge::print_cache_stats() {
    if (impl->dc) {
        impl->dc->print_stats();
    }
}
