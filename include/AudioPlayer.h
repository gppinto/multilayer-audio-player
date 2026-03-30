#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <string>
#include <vector>
#include <atomic>
#include <memory>
#include "AudioEngine.h"

// Wrapper class that maintains old AudioPlayer interface
// but uses native AudioEngine internally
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
    void set_volume(float vol);  // NOW WORKS IN REAL-TIME!
    
    // Status queries
    bool is_playing() const;
    bool is_paused() const { return is_paused_; }
    bool is_loaded() const { return is_loaded_; }
    int get_play_count() const;
    float get_position() const;
    float get_duration() const;
    float get_volume() const { return volume_; }
    
    const std::string& get_filepath() const { return filepath_; }
    
    // Get the underlying sample for waveform visualization
    AudioSample* get_sample() { return sample_.get(); }

private:
    static AudioEngine* get_engine();
    
    std::string filepath_;
    std::shared_ptr<AudioSample> sample_;
    std::vector<int> instance_ids_;  // Track all instances we create
    
    std::atomic<float> volume_{0.7f};
    std::atomic<bool> loop_enabled_{true};
    std::atomic<bool> is_paused_{false};
    std::atomic<bool> is_loaded_{false};
};

#endif // AUDIOPLAYER_H
