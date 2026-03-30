#ifndef AUDIOENGINE_H
#define AUDIOENGINE_H

#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <alsa/asoundlib.h>

// Audio sample class - holds decoded PCM data
class AudioSample {
public:
    AudioSample() = default;
    ~AudioSample() { 
        if (pcm_data_) free(pcm_data_);
    }

    // Load from file (MP3/WAV/FLAC/etc)
    bool load(const std::string& filepath);
    
    // Accessors
    float* data() { return pcm_data_; }
    const float* data() const { return pcm_data_; }
    size_t frames() const { return total_frames_; }
    int channels() const { return channels_; }
    int samplerate() const { return samplerate_; }
    float duration() const { 
        return samplerate_ > 0 ? float(total_frames_) / samplerate_ : 0.0f; 
    }
    
    // Get samples for visualization
    void get_waveform_samples(float* output, int num_samples) const;

private:
    float* pcm_data_ = nullptr;
    size_t total_frames_ = 0;
    int channels_ = 0;
    int samplerate_ = 0;
};

// Playback instance - represents one playing occurrence of a sample
struct PlaybackInstance {
    int id = -1;  // Unique ID for this instance
    std::shared_ptr<AudioSample> sample;
    size_t current_frame = 0;
    std::atomic<float> volume{1.0f};
    std::atomic<bool> looping{true};
    std::atomic<bool> paused{false};
    std::atomic<bool> active{true};
    
    // Get next frame with volume applied
    void get_next_frame(float* output, int channels) {
        if (!sample || current_frame >= sample->frames()) {
            if (looping && sample) {
                current_frame = 0;
            } else {
                active = false;
                for (int c = 0; c < channels; c++) output[c] = 0.0f;
                return;
            }
        }
        
        float vol = volume.load(std::memory_order_relaxed);
        const float* src = sample->data() + (current_frame * sample->channels());
        
/*        for (int c = 0; c < channels; c++) {
            if (c < sample->channels()) {
                output[c] = src[c] * vol;
            } else {
                output[c] = 0.0f;
            }
        }
*/        
        
for (int c = 0; c < channels; c++) {
    int src_c = (c < sample->channels()) ? c : (sample->channels() - 1);
    output[c] = src[src_c] * vol;
}


if (!paused) {
            current_frame++;
        }
    }
};

// Main audio engine - handles mixing and ALSA output
class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();
    
    bool initialize(int samplerate = 44100, int channels = 2);
    void shutdown();
    
    // Playback control
    int play(std::shared_ptr<AudioSample> sample, float volume = 1.0f, bool loop = true);
    void stop(int instance_id);
    void stop_all();
    void pause(int instance_id);
    void resume(int instance_id);
    void set_volume(int instance_id, float volume);
    
    // Get all instances of a specific sample
    std::vector<int> get_instances_of_sample(AudioSample* sample);
    
    // Query
    bool is_playing(int instance_id) const;
    int get_active_count() const;
    float get_position(int instance_id) const;

private:
    void audio_thread();
    void mix_audio(float* output, size_t frames);
    
    snd_pcm_t* alsa_handle_ = nullptr;
    int samplerate_ = 44100;
    int channels_ = 2;
    
    std::vector<std::shared_ptr<PlaybackInstance>> instances_;
    mutable std::mutex instances_mutex_;
    int next_instance_id_ = 0;
    
    std::unique_ptr<std::thread> audio_thread_;
    std::atomic<bool> running_{false};
};

#endif // AUDIOENGINE_H
