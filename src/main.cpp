#include "AudioPlayer.h"
#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <algorithm>
#include <iomanip>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

class SimplePlayerApp {
public:
    void run() {
        std::cout << "=== MP3/WAV Multi-Player (C++) ===" << std::endl;
        std::cout << "High-Performance Audio Engine\n" << std::endl;
        
        while (true) {
            print_menu();
            std::string choice;
            std::getline(std::cin, choice);
            
            if (choice == "1") load_folder();
            else if (choice == "2") list_tracks();
            else if (choice == "3") play_track();
            else if (choice == "4") pause_track();
            else if (choice == "5") stop_track();
            else if (choice == "6") set_volume_menu();
            else if (choice == "7") toggle_loop();
            else if (choice == "8") show_status();
            else if (choice == "9") stop_all();
            else if (choice == "0" || choice == "q") break;
            else std::cout << "Invalid choice!\n" << std::endl;
        }
        
        // Cleanup
        for (auto& player : players_) {
            player->stop_all();
        }
        std::cout << "Goodbye!" << std::endl;
    }

private:
    std::vector<std::unique_ptr<AudioPlayer>> players_;
    
    void print_menu() {
        std::cout << "\n--- MENU ---" << std::endl;
        std::cout << "1. Load folder" << std::endl;
        std::cout << "2. List tracks" << std::endl;
        std::cout << "3. Play track" << std::endl;
        std::cout << "4. Pause track" << std::endl;
        std::cout << "5. Stop one instance" << std::endl;
        std::cout << "6. Set volume" << std::endl;
        std::cout << "7. Toggle loop" << std::endl;
        std::cout << "8. Show status" << std::endl;
        std::cout << "9. Stop all" << std::endl;
        std::cout << "0. Exit" << std::endl;
        std::cout << "\nChoice: ";
    }
    
    void load_folder() {
        std::string folder_path;
        std::cout << "Enter folder path: ";
        std::getline(std::cin, folder_path);
        
        if (!fs::exists(folder_path) || !fs::is_directory(folder_path)) {
            std::cout << "Invalid folder path!" << std::endl;
            return;
        }
        
        std::vector<fs::path> audio_files;
        for (const auto& entry : fs::directory_iterator(folder_path)) {
            if (entry.is_regular_file()) {
                auto ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                if (ext == ".mp3" || ext == ".wav") {
                    audio_files.push_back(entry.path());
                }
            }
        }
        
        std::sort(audio_files.begin(), audio_files.end());
        
        int loaded = 0;
        for (const auto& file : audio_files) {
            auto player = std::make_unique<AudioPlayer>(file.string());
            if (player->load()) {
                players_.push_back(std::move(player));
                loaded++;
            }
        }
        
        std::cout << "Loaded " << loaded << " audio files." << std::endl;
    }
    
    void list_tracks() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        std::cout << "\n=== TRACKS ===" << std::endl;
        for (size_t i = 0; i < players_.size(); ++i) {
            const auto& player = players_[i];
            fs::path p(player->get_filepath());
            std::cout << "[" << i << "] " << p.filename().string();
            std::cout << " (" << std::fixed << std::setprecision(1) << player->get_duration() << "s";
            std::cout << ", " << player->get_play_count() << " playing";
            std::cout << ", vol=" << std::fixed << std::setprecision(2) << (player->is_playing() ? 1.0 : 0.0);
            std::cout << ")" << std::endl;
        }
    }
    
    void play_track() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        list_tracks();
        std::cout << "\nEnter track number to play: ";
        std::string input;
        std::getline(std::cin, input);
        
        try {
            size_t idx = std::stoul(input);
            if (idx >= players_.size()) {
                std::cout << "Invalid track number!" << std::endl;
                return;
            }
            players_[idx]->play();
            std::cout << "Playing track " << idx << std::endl;
        } catch (...) {
            std::cout << "Invalid input!" << std::endl;
        }
    }
    
    void pause_track() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        list_tracks();
        std::cout << "\nEnter track number to pause/unpause: ";
        std::string input;
        std::getline(std::cin, input);
        
        try {
            size_t idx = std::stoul(input);
            if (idx >= players_.size()) {
                std::cout << "Invalid track number!" << std::endl;
                return;
            }
            
            if (players_[idx]->is_paused()) {
                players_[idx]->unpause_all();
                std::cout << "Unpaused track " << idx << std::endl;
            } else {
                players_[idx]->pause_all();
                std::cout << "Paused track " << idx << std::endl;
            }
        } catch (...) {
            std::cout << "Invalid input!" << std::endl;
        }
    }
    
    void stop_track() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        list_tracks();
        std::cout << "\nEnter track number to stop one instance: ";
        std::string input;
        std::getline(std::cin, input);
        
        try {
            size_t idx = std::stoul(input);
            if (idx >= players_.size()) {
                std::cout << "Invalid track number!" << std::endl;
                return;
            }
            players_[idx]->stop();
            std::cout << "Stopped one instance of track " << idx << std::endl;
        } catch (...) {
            std::cout << "Invalid input!" << std::endl;
        }
    }
    
    void set_volume_menu() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        list_tracks();
        std::cout << "\nEnter track number: ";
        std::string input;
        std::getline(std::cin, input);
        
        try {
            size_t idx = std::stoul(input);
            if (idx >= players_.size()) {
                std::cout << "Invalid track number!" << std::endl;
                return;
            }
            
            std::cout << "Enter volume (0.0 to 1.0): ";
            std::getline(std::cin, input);
            float vol = std::stof(input);
            players_[idx]->set_volume(vol);
            std::cout << "Volume set to " << vol << std::endl;
        } catch (...) {
            std::cout << "Invalid input!" << std::endl;
        }
    }
    
    void toggle_loop() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        list_tracks();
        std::cout << "\nEnter track number: ";
        std::string input;
        std::getline(std::cin, input);
        
        try {
            size_t idx = std::stoul(input);
            if (idx >= players_.size()) {
                std::cout << "Invalid track number!" << std::endl;
                return;
            }
            
            std::cout << "Enable loop? (y/n): ";
            std::getline(std::cin, input);
            bool enable = (input == "y" || input == "Y");
            players_[idx]->set_loop(enable);
            std::cout << "Loop " << (enable ? "enabled" : "disabled") << std::endl;
        } catch (...) {
            std::cout << "Invalid input!" << std::endl;
        }
    }
    
    void show_status() {
        if (players_.empty()) {
            std::cout << "No tracks loaded." << std::endl;
            return;
        }
        
        std::cout << "\n=== STATUS ===" << std::endl;
        int total_playing = 0;
        for (size_t i = 0; i < players_.size(); ++i) {
            const auto& player = players_[i];
            if (player->is_playing()) {
                fs::path p(player->get_filepath());
                std::cout << "[" << i << "] " << p.filename().string() << std::endl;
                std::cout << "  Playing: " << player->get_play_count() << " instances" << std::endl;
                std::cout << "  Position: " << std::fixed << std::setprecision(1) 
                          << player->get_position() << "/" << player->get_duration() << "s" << std::endl;
                std::cout << "  Paused: " << (player->is_paused() ? "Yes" : "No") << std::endl;
                total_playing += player->get_play_count();
            }
        }
        std::cout << "\nTotal instances playing: " << total_playing << std::endl;
    }
    
    void stop_all() {
        for (auto& player : players_) {
            player->stop_all();
        }
        std::cout << "All tracks stopped." << std::endl;
    }
};

int main(int argc, char* argv[]) {
    SimplePlayerApp app;
    app.run();
    return 0;
}
