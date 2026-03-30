#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <string>
#include <vector>
#include <atomic>
#include <memory>
#include <thread>
#include <chrono>
#include <mutex>
#include <unistd.h>
#include <signal.h>

// High-performance audio player using FFplay backend with concurrent mixing
class AudioPlayer {
public:
    explicit AudioPlayer(const std::string& filepath);
    ~AudioPlayer();

    // Core operations
    bool load();
    void play();
    void pause_all();
    void unpause_all();
    void stop();
    void stop_all();
    
    // Configuration
    void set_loop(bool enabled);
    void set_volume(float vol);  // 0.0 to 1.0
    
    // Status queries
    bool is_playing() const;
    bool is_paused() const { return is_paused_; }
    bool is_loaded() const { return is_loaded_; }
    int get_play_count() const;
    float get_position() const;
    float get_duration() const { return duration_; }
    float get_volume() const { return volume_; }  // Get current volume
    
    const std::string& get_filepath() const { return filepath_; }

private:
    struct PlaybackInstance {
        pid_t process_id{-1};
        std::unique_ptr<std::thread> monitor_thread;
        std::atomic<bool> active{true};
        std::atomic<bool> paused{false};
        std::chrono::high_resolution_clock::time_point start_time;
        float pause_position{0.0f};
    };

    std::string filepath_;
    std::atomic<float> volume_{0.7f};
    std::atomic<float> duration_{0.0f};
    std::atomic<bool> loop_enabled_{true};
    std::atomic<bool> is_paused_{false};
    std::atomic<bool> is_loaded_{false};
    std::atomic<int> active_instances_{0};
    
    // Playback instances
    std::vector<std::shared_ptr<PlaybackInstance>> instances_;
    mutable std::mutex instances_mutex_;
    
    // Helper functions
    float get_duration_ffprobe() const;
    void playback_worker(std::shared_ptr<PlaybackInstance> instance);
    void monitor_process(std::shared_ptr<PlaybackInstance> instance);
    void cleanup_finished_instances();
};

#endif // AUDIOPLAYER_H
