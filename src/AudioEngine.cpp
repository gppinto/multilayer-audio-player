#include "AudioEngine.h"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <sndfile.h>

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

////////////////////////////////////////////////////////////////////////////////////////
// AUDIOSAMPLE IMPLEMENTATION
////////////////////////////////////////////////////////////////////////////////////////

bool AudioSample::load(const std::string& filepath) {
    // Try MP3 first
    drmp3 mp3;
    if (drmp3_init_file(&mp3, filepath.c_str(), nullptr)) {
        std::cout << "Loading MP3: " << filepath << std::endl;
        
        total_frames_ = drmp3_get_pcm_frame_count(&mp3);
        channels_ = mp3.channels;
        samplerate_ = mp3.sampleRate;
        
        pcm_data_ = (float*)malloc(total_frames_ * channels_ * sizeof(float));
        if (!pcm_data_) {
            drmp3_uninit(&mp3);
            return false;
        }
        
        drmp3_read_pcm_frames_f32(&mp3, total_frames_, pcm_data_);
        drmp3_uninit(&mp3);
        
        std::cout << "  Frames: " << total_frames_ 
                  << ", Channels: " << channels_
                  << ", Rate: " << samplerate_ << std::endl;
        return true;
    }
    
    // Try libsndfile (WAV, FLAC, OGG, etc)
    SF_INFO info{};
    SNDFILE* snd = sf_open(filepath.c_str(), SFM_READ, &info);
    if (snd) {
        std::cout << "Loading via libsndfile: " << filepath << std::endl;
        
        total_frames_ = info.frames;
        channels_ = info.channels;
        samplerate_ = info.samplerate;
        
        pcm_data_ = (float*)malloc(total_frames_ * channels_ * sizeof(float));
        if (!pcm_data_) {
            sf_close(snd);
            return false;
        }
        
        sf_readf_float(snd, pcm_data_, total_frames_);
        sf_close(snd);
        
        std::cout << "  Frames: " << total_frames_ 
                  << ", Channels: " << channels_
                  << ", Rate: " << samplerate_ << std::endl;
        return true;
    }
    
    std::cerr << "Failed to load audio file: " << filepath << std::endl;
    return false;
}

void AudioSample::get_waveform_samples(float* output, int num_samples) const {
    if (!pcm_data_ || total_frames_ == 0) {
        for (int i = 0; i < num_samples; i++) {
            output[i] = 0.0f;
        }
        return;
    }
    
    // Downsample to requested number of samples
    size_t step = total_frames_ / num_samples;
    if (step < 1) step = 1;
    
    for (int i = 0; i < num_samples && i * step < total_frames_; i++) {
        // Average all channels for mono waveform
        float sum = 0.0f;
        const float* frame = pcm_data_ + (i * step * channels_);
        for (int c = 0; c < channels_; c++) {
            sum += frame[c];
        }
        output[i] = sum / channels_;
    }
}

////////////////////////////////////////////////////////////////////////////////////////
// AUDIOENGINE IMPLEMENTATION
////////////////////////////////////////////////////////////////////////////////////////

AudioEngine::AudioEngine() {
}

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::initialize(int samplerate, int channels) {
    samplerate_ = samplerate;
    channels_ = channels;
    
    // Open ALSA device
    int err = snd_pcm_open(&alsa_handle_, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (err < 0) {
        std::cerr << "ALSA open error: " << snd_strerror(err) << std::endl;
        return false;
    }
    
    // Set hardware parameters
    snd_pcm_hw_params_t* params;
    snd_pcm_hw_params_malloc(&params);
    snd_pcm_hw_params_any(alsa_handle_, params);
    
    snd_pcm_hw_params_set_access(alsa_handle_, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(alsa_handle_, params, SND_PCM_FORMAT_FLOAT_LE);
    snd_pcm_hw_params_set_channels(alsa_handle_, params, channels_);
    
    unsigned int rate = samplerate_;
    snd_pcm_hw_params_set_rate_near(alsa_handle_, params, &rate, 0);
    
    snd_pcm_uframes_t buffer_size = 4096;
    snd_pcm_hw_params_set_buffer_size_near(alsa_handle_, params, &buffer_size);
    
    snd_pcm_uframes_t period_size = 1024;
    snd_pcm_hw_params_set_period_size_near(alsa_handle_, params, &period_size, 0);
    
    err = snd_pcm_hw_params(alsa_handle_, params);
    if (err < 0) {
        std::cerr << "ALSA hw_params error: " << snd_strerror(err) << std::endl;
        snd_pcm_hw_params_free(params);
        return false;
    }
    
    snd_pcm_hw_params_free(params);
    snd_pcm_prepare(alsa_handle_);
    
    // Start audio thread
    running_ = true;
    audio_thread_ = std::make_unique<std::thread>(&AudioEngine::audio_thread, this);
    
    std::cout << "AudioEngine initialized: " << samplerate_ << "Hz, " 
              << channels_ << " channels" << std::endl;
    
    return true;
}

void AudioEngine::shutdown() {
    running_ = false;
    
    if (audio_thread_ && audio_thread_->joinable()) {
        audio_thread_->join();
    }
    
    if (alsa_handle_) {
        snd_pcm_drain(alsa_handle_);
        snd_pcm_close(alsa_handle_);
        alsa_handle_ = nullptr;
    }
    
    std::lock_guard<std::mutex> lock(instances_mutex_);
    instances_.clear();
}

int AudioEngine::play(std::shared_ptr<AudioSample> sample, float volume, bool loop) {
    if (!sample || !sample->data()) return -1;
    
    auto instance = std::make_shared<PlaybackInstance>();
    instance->sample = sample;
    instance->volume = volume;
    instance->looping = loop;
    instance->current_frame = 0;
    instance->paused = false;
    instance->active = true;
    
    std::lock_guard<std::mutex> lock(instances_mutex_);
    int id = next_instance_id_++;
    instance->id = id;  // Store ID in instance
    instances_.push_back(instance);
    
    std::cout << "Playing instance " << id << " (volume=" << volume << ")" << std::endl;
    
    return id;
}

void AudioEngine::stop(int instance_id) {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst && inst->id == instance_id) {
            inst->active = false;
            std::cout << "Stopped instance " << instance_id << std::endl;
            return;
        }
    }
}

void AudioEngine::stop_all() {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst) inst->active = false;
    }
    std::cout << "Stopped all instances" << std::endl;
}

void AudioEngine::pause(int instance_id) {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst && inst->id == instance_id) {
            inst->paused = true;
            return;
        }
    }
}

void AudioEngine::resume(int instance_id) {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst && inst->id == instance_id) {
            inst->paused = false;
            return;
        }
    }
}

void AudioEngine::set_volume(int instance_id, float volume) {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (auto& inst : instances_) {
        if (inst && inst->id == instance_id) {
            inst->volume = std::clamp(volume, 0.0f, 1.0f);
            return;
        }
    }
}

std::vector<int> AudioEngine::get_instances_of_sample(AudioSample* sample) {
    std::vector<int> result;
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (const auto& inst : instances_) {
        if (inst && inst->sample.get() == sample && inst->active) {
            result.push_back(inst->id);
        }
    }
    return result;
}

bool AudioEngine::is_playing(int instance_id) const {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (const auto& inst : instances_) {
        if (inst && inst->id == instance_id) {
            return inst->active;
        }
    }
    return false;
}

int AudioEngine::get_active_count() const {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    int count = 0;
    for (const auto& inst : instances_) {
        if (inst && inst->active) count++;
    }
    return count;
}

float AudioEngine::get_position(int instance_id) const {
    std::lock_guard<std::mutex> lock(instances_mutex_);
    for (const auto& inst : instances_) {
        if (inst && inst->id == instance_id && inst->sample) {
            return float(inst->current_frame) / inst->sample->samplerate();
        }
    }
    return 0.0f;
}

void AudioEngine::audio_thread() {
    const size_t period_frames = 1024;
    std::vector<float> mix_buffer(period_frames * channels_);
    
    while (running_) {
        // Mix all active instances
        mix_audio(mix_buffer.data(), period_frames);
        
        // Write to ALSA
        size_t frames_written = 0;
        while (frames_written < period_frames && running_) {
            int result = snd_pcm_writei(alsa_handle_, 
                                       mix_buffer.data() + (frames_written * channels_),
                                       period_frames - frames_written);
            
            if (result < 0) {
                snd_pcm_recover(alsa_handle_, result, 0);
            } else {
                frames_written += result;
            }
        }
    }
}

void AudioEngine::mix_audio(float* output, size_t frames) {
    // Clear output buffer
    memset(output, 0, frames * channels_ * sizeof(float));
    
    std::lock_guard<std::mutex> lock(instances_mutex_);
    
    // Mix all active instances
    std::vector<float> temp_frame(channels_);
    
    for (size_t frame = 0; frame < frames; frame++) {
        for (auto& inst : instances_) {
            if (!inst || !inst->active || !inst->sample) continue;
            
            // Get next frame from this instance
            inst->get_next_frame(temp_frame.data(), channels_);
            
            // Mix into output
            for (int c = 0; c < channels_; c++) {
                output[frame * channels_ + c] += temp_frame[c];
            }
        }
    }
    
    // Cleanup finished instances
    instances_.erase(
        std::remove_if(instances_.begin(), instances_.end(),
            [](const std::shared_ptr<PlaybackInstance>& inst) {
                return !inst || !inst->active;
            }),
        instances_.end()
    );
}
