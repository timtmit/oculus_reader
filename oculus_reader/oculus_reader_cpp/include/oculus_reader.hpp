#pragma once

#include <Eigen/Dense>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>
#include "oculus_button_parser.hpp"
#include "oculus_controller_mode.hpp"

using ControllerMode = oculus_reader::ControllerMode;

class OculusReader
{
public:
    using Transform = Eigen::Matrix4d;
    using Transforms = std::unordered_map<char, Transform>;
    using Buttons = oculus_reader::Buttons;

    // One headset sample. seq increments on every new sample (0 = none yet); stamp is when the headset
    // emitted it, in host system-clock seconds (headset logcat time, mapped onto the host clock).
    struct Sample
    {
        Transforms transforms;
        Buttons buttons;
        std::uint64_t seq{0};
        double stamp{0.0};
    };

    OculusReader(
        const std::string& ip_address,
        int port,
        const std::string& apk_name,
        bool print_fps,
        bool run,
        ControllerMode controller_mode);

    ~OculusReader();

    OculusReader(const OculusReader&) = delete;
    OculusReader& operator=(const OculusReader&) = delete;

    void run();
    void stop();

    bool install(
        const std::string& apk_path = "",
        bool verbose = true,
        bool reinstall = false);

    bool uninstall(bool verbose = true);

    // ----------------------------------------------------------------
    // Prevents the headset from going to sleep (and thus stopping the
    // data stream) when it isn't being worn, by faking a "worn" state
    // to the proximity sensor. Call disable_sleep() once after run(),
    // and restore_sleep() when you're done testing / before leaving
    // the headset unattended for a while.
    // ----------------------------------------------------------------
    bool disable_sleep();
    bool restore_sleep();

    // stop() calls restore_sleep() by default. A headset left on a table for teleoperation should
    // not: once asleep, its position tracking (SLAM) only restarts in 6DoF after the headset moves,
    // so the next run would get no measured controller position until someone picks it up.
    void set_restore_sleep_on_stop(bool restore) { restore_sleep_on_stop_ = restore; }

    std::pair<Transforms, Buttons>
    get_transformations_and_buttons() const;

    // Latest sample with its sequence number and stamp: a consumer polling faster than the headset
    // (~72 Hz) can tell new samples from repeats.
    Sample get_sample() const;

    std::pair<Transforms, Buttons>
    process_data(const std::string& data);

    std::string extract_data(const std::string& line) const;

    bool is_running() const;

private:
    struct AdbDevice
    {
        std::string serial;
        bool valid{false};
    };

    AdbDevice get_device();

    AdbDevice get_network_device(int retry = 0);
    AdbDevice get_usb_device();

    bool execute_adb_command(
        const std::vector<std::string>& args,
        std::string* output = nullptr) const;

    bool start_activity();

    bool broadcast_intent(const std::string& action) const;

    void read_logcat();

    void update_state(
        const Transforms& transforms,
        const Buttons& buttons,
        double stamp);

    // Headset logcat time -> host clock. The offset is the smallest (receive - emit) seen: the
    // least-delayed line. It may creep up slowly (clock drift), never jumps up on a late line.
    double to_host_time(double headset_time, double receive_time);

    static bool parse_transform(
        const std::string& value,
        Transform& transform);

    static void print_error(const std::string& message);

private:
    std::atomic<bool> running_{false};

    Transforms last_transforms_;
    Buttons last_buttons_;
    bool restore_sleep_on_stop_{true};
    std::uint64_t seq_{0};
    double stamp_{0.0};

    bool clock_offset_valid_{false};
    double clock_offset_{0.0};
    double last_receive_time_{0.0};

    mutable std::mutex mutex_;

    std::thread thread_;

    ControllerMode controller_mode_;
    std::string ip_address_;
    int port_;

    std::string apk_name_;

    bool print_fps_;

    std::string tag_{"wE9ryARX"};

    AdbDevice device_;
};