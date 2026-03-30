#include "AudioPlayer.h"
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <array>
#include <cmath>
#include <sys/wait.h>

AudioPlayer::AudioPlayer(const std::string& filepath)
    : filepath_(filepath) {
}

AudioPlayer::~AudioPlayer() {
    stop_all();
}

float AudioPlayer::get_duration_ffprobe() const {
    std::string cmd = "ffprobe -v error -show_entries format=duration "
                     "-of default=noprint_wrappers=1:nokey=1 \"" + filepath_ + "\" 2>/dev/null";
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return 0.0f;
    
    std::array<char, 128> buffer;
    std::string result;
    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        result += buffer.data();
    }
    pclose(pipe);
    
    try {
        return std::stof(result);
    } catch (...) {
        return 0.0f;
    }
}

bool AudioPlayer::load() {
    // Get duration using ffprobe
    float duration = get_duration_ffprobe();
    
    if (duration <= 0.0f) {
        std::cerr << "Error loading " << filepath_ << ": Could not determine duration" << std::endl;
        return false;
    }
    
    duration_ = duration;
    
    // Disable looping for short sounds
    if (duration_ < 5.0f) {
        loop_enabled_ = false;
    }
    
    is_loaded_ = true;
    std::cout << "Loaded: " << filepath_ << " (" << duration_ << "s)" << std::endl;
    
    return true;
}

void AudioPlayer::play() {
    if (!is_loaded_) return;
    
    cleanup_finished_instances();
    
    auto instance = std::make_shared<PlaybackInstance>();
    instance->start_time = std::chrono::high_resolution_clock::now();
    
    // Start playback thread
    instance->monitor_thread = std::make_unique<std::thread>(&AudioPlayer::playback_worker, this, instance);
    
    {
        std::lock_guard<std::mutex> lock(instances_mutex_);
        instances_.push_back(instance);
        active_instances_++;
    }
    
    is_paused_ = false;
}

void AudioPlayer::playback_worker(std::shared_ptr<PlaybackInstance> instance) {
    // Fork a process to run ffplay
    pid_t pid = fork();
    
    if (pid == 0) {
        // Child process: execute ffplay
        float vol = volume_.load(std::memory_order_relaxed);
        
        // Build volume filter
        std::string vol_filter = "volume=" + std::to_string(vol);
        
        // Build command arguments
        std::vector<const char*> args;
        args.push_back("ffplay");
        args.push_back("-nodisp");           // No video display
        args.push_back("-autoexit");         // Exit when done
        args.push_back("-af");               // Audio filter
        args.push_back(vol_filter.c_str());
        
        // Add loop if enabled
        if (loop_enabled_) {
            args.push_back("-loop");
            args.push_back("0");  // Loop infinitely
        }
        
        args.push_back(filepath_.c_str());
        args.push_back(nullptr);
        
        // Redirect stderr to /dev/null to suppress ffplay messages
        freopen("/dev/null", "w", stderr);
        
        // Execute ffplay
        execvp("ffplay", const_cast<char* const*>(args.data()));
        
        // If execvp fails
        std::cerr << "Failed to execute ffplay" << std::endl;
        exit(1);
    } else if (pid > 0) {
        // Parent process: monitor the child
        instance->process_id = pid;
        
        // Monitor loop
        int status;
        while (instance->active) {
            // Check if child process has finished
            int result = waitpid(pid, &status, WNOHANG);
            if (result > 0) {
                // Process finished
                break;
            } else if (result < 0) {
                // Error
                std::cerr << "Error waiting for process: " << pid << std::endl;
                break;
            }
            
            // Handle pause requests
            if (instance->paused) {
                kill(pid, SIGSTOP);  // Pause the process
                while (instance->paused && instance->active) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
                if (instance->active) {
                    kill(pid, SIGCONT);  // Resume the process
                }
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        
        // Stop the process if still running
        if (instance->active) {
            kill(pid, SIGTERM);
            waitpid(pid, &status, 0);
        }
        
        active_instances_--;
    } else {
        // Fork failed
        std::cerr << "Failed to fork process for playback" << std::endl;
        active_instances_--;
    }
}

void AudioPlayer::pause_all() {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst && inst->active) {
            inst->paused = true;
            if (inst->process_id > 0) {
                kill(inst->process_id, SIGSTOP);
            }
        }
    }
    is_paused_ = true;
}

void AudioPlayer::unpause_all() {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst && inst->active) {
            inst->paused = false;
            if (inst->process_id > 0) {
                kill(inst->process_id, SIGCONT);
            }
        }
    }
    is_paused_ = false;
}

void AudioPlayer::stop() {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    if (!instances_.empty()) {
        auto& inst = instances_.back();
        if (inst) {
            inst->active = false;
            if (inst->process_id > 0) {
                kill(inst->process_id, SIGTERM);
            }
            if (inst->monitor_thread && inst->monitor_thread->joinable()) {
                inst->monitor_thread->join();
            }
        }
        instances_.pop_back();
    }
}

void AudioPlayer::stop_all() {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst) {
            inst->active = false;
            if (inst->process_id > 0) {
                kill(inst->process_id, SIGTERM);
            }
            if (inst->monitor_thread && inst->monitor_thread->joinable()) {
                inst->monitor_thread->join();
            }
        }
    }
    instances_.clear();
}

void AudioPlayer::cleanup_finished_instances() {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    instances_.erase(
        std::remove_if(instances_.begin(), instances_.end(),
            [](const std::shared_ptr<PlaybackInstance>& inst) {
                return !inst || !inst->active;
            }),
        instances_.end()
    );
}

void AudioPlayer::set_loop(bool enabled) {
    loop_enabled_ = enabled;
}

void AudioPlayer::set_volume(float vol) {
    volume_ = std::clamp(vol, 0.0f, 1.0f);
    // Note: Volume change will only apply to new playback instances
    // Current instances use the volume they were started with
}

bool AudioPlayer::is_playing() const {
    return active_instances_ > 0;
}

int AudioPlayer::get_play_count() const {
    return active_instances_.load();
}

float AudioPlayer::get_position() const {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    if (instances_.empty() || duration_ == 0.0f) return 0.0f;
    
    auto& first = instances_.front();
    if (!first) return 0.0f;
    
    if (is_paused_) {
        return first->pause_position;
    }
    
    auto now = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - first->start_time);
    float pos = elapsed.count() / 1000.0f;
    
    return fmod(pos, duration_);
}

void AudioPlayer::monitor_process(std::shared_ptr<PlaybackInstance> instance) {
    // This is now integrated into playback_worker
}
