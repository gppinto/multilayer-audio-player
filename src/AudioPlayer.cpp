#include "AudioPlayer.h"
#include <iostream>
#include <algorithm>

// Global audio engine (singleton)
static AudioEngine* g_engine = nullptr;

AudioEngine* AudioPlayer::get_engine() {
    if (!g_engine) {
        g_engine = new AudioEngine();
        g_engine->initialize(44100, 2);
        std::cout << "AudioEngine initialized" << std::endl;
    }
    return g_engine;
}

AudioPlayer::AudioPlayer(const std::string& filepath)
    : filepath_(filepath) {
    sample_ = std::make_shared<AudioSample>();
}

AudioPlayer::~AudioPlayer() {
    stop_all();
}

bool AudioPlayer::load() {
    if (!sample_->load(filepath_)) {
        std::cerr << "Failed to load: " << filepath_ << std::endl;
        return false;
    }
    
    // Disable looping for short sounds
    if (sample_->duration() < 5.0f) {
        loop_enabled_ = false;
    }
    
    is_loaded_ = true;
    std::cout << "Loaded: " << filepath_ << " (" << sample_->duration() << "s)" << std::endl;
    
    return true;
}

void AudioPlayer::play() {
    if (!is_loaded_) return;
    
    float vol = volume_.load(std::memory_order_relaxed);
    bool loop = loop_enabled_.load(std::memory_order_relaxed);
    
    int id = get_engine()->play(sample_, vol, loop);
    if (id >= 0) {
        instance_ids_.push_back(id);
        std::cout << "Playing instance " << id << " (volume=" << vol << ", loop=" << loop << ")" << std::endl;
    }
    
    is_paused_ = false;
}

void AudioPlayer::pause_all() {
    for (int id : instance_ids_) {
        get_engine()->pause(id);
    }
    is_paused_ = true;
    std::cout << "Paused all instances" << std::endl;
}

void AudioPlayer::unpause_all() {
    for (int id : instance_ids_) {
        get_engine()->resume(id);
    }
    is_paused_ = false;
    std::cout << "Resumed all instances" << std::endl;
}

void AudioPlayer::stop() {
    if (!instance_ids_.empty()) {
        int id = instance_ids_.back();
        get_engine()->stop(id);
        instance_ids_.pop_back();
        std::cout << "Stopped instance " << id << std::endl;
    }
}

void AudioPlayer::stop_all() {
    for (int id : instance_ids_) {
        get_engine()->stop(id);
    }
    instance_ids_.clear();
    std::cout << "Stopped all instances for " << filepath_ << std::endl;
}

void AudioPlayer::set_loop(bool enabled) {
    loop_enabled_ = enabled;
    // Note: This only affects NEW instances
    // Existing instances keep their loop setting
}

void AudioPlayer::set_volume(float vol) {
    vol = std::clamp(vol, 0.0f, 1.0f);
    volume_ = vol;
    
    // *** THIS IS THE KEY DIFFERENCE ***
    // Update ALL existing instances in REAL-TIME!
    for (int id : instance_ids_) {
        get_engine()->set_volume(id, vol);
    }
    
    std::cout << "Set volume to " << vol << " for all instances" << std::endl;
}

bool AudioPlayer::is_playing() const {
    // Check if any instance is still active
    for (int id : instance_ids_) {
        if (get_engine()->is_playing(id)) {
            return true;
        }
    }
    return false;
}

int AudioPlayer::get_play_count() const {
    // Count active instances
    int count = 0;
    for (int id : instance_ids_) {
        if (get_engine()->is_playing(id)) {
            count++;
        }
    }
    return count;
}

float AudioPlayer::get_position() const {
    if (instance_ids_.empty()) return 0.0f;
    
    // Return position of first instance
    return get_engine()->get_position(instance_ids_.front());
}

float AudioPlayer::get_duration() const {
    if (!sample_) return 0.0f;
    return sample_->duration();
}
