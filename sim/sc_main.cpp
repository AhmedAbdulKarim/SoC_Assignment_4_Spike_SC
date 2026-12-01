#include <systemc.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "spike_bridge.h"

static uint64_t get_sc_time_ns() {
    return static_cast<uint64_t>(sc_time_stamp().value() / 1000ULL);
}

SC_MODULE(SpikeCPU) {
    sc_in<bool> clk;
    SpikeBridge* spike;
    uint64_t total_steps = 0;

    void on_clk() {
        if (!spike->step_one()) {
            std::cout << "[SystemC] Target exited at " << sc_time_stamp()
                      << " (total single-stepped instructions: " << total_steps << ")\n";
            sc_stop();
            return;
        }
        total_steps++;
    }

    SC_CTOR(SpikeCPU) : spike(nullptr) {
        SC_METHOD(on_clk);
        sensitive << clk.pos();
        dont_initialize();
    }
};

int sc_main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0]
                  << " <riscv_binary> [miss_log_file] [dc_config]\n";
        return 1;
    }

    std::string target_bin = argv[1];
    std::string log_file   = (argc >= 3) ? argv[2] : "cache_misses.log";
    std::string dc_cfg     = (argc >= 4) ? argv[3] : "64:8:64";

    const char* env_pk = std::getenv("PK_PATH");
    std::string pk_path = env_pk ? env_pk : "/opt/riscv/riscv64-unknown-elf/bin/pk";

    sc_set_time_resolution(1, SC_PS);

    std::vector<std::string> htif_args = { pk_path, target_bin };

    SpikeBridge bridge(htif_args, dc_cfg, log_file, &get_sc_time_ns);
    bridge.start();

    // 1 GHz clock: 1 ns period, 50% duty cycle, first posedge at 1 ns
    sc_clock clk("clk", 1, SC_NS, 0.5, 1, SC_NS, true);

    SpikeCPU cpu("spike_cpu");
    cpu.spike = &bridge;
    cpu.clk(clk);

    std::cout << "[SystemC] Starting 1 GHz single-step simulation of "
              << target_bin << " (D$=" << dc_cfg << ")...\n";
    sc_start();

    int rc = bridge.finish();
    std::cout << "[SystemC] Cache miss log written to: " << log_file
              << " (exit code: " << rc << ")\n";
    return rc;
}
