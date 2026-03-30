"""MP3/WAV Multi-Player - Optimized"""
import tkinter as tk
from tkinter import filedialog, ttk, messagebox
import pygame
import os
from pathlib import Path
import threading
import time
import subprocess


class AudioPlayer:
    def __init__(self, filepath):
        self.filepath = filepath
        self.sound = None
        self.channels = []
        self.volume = 0.7
        self.duration = 0
        self.loop_enabled = True
        self.start_times = []
        self.is_paused = False
        self.pause_position = 0
        self.is_loaded = False
        
    def get_duration_ffprobe(self):
        """Get duration using ffprobe (faster and more accurate)"""
        try:
            result = subprocess.run(
                ['ffprobe', '-v', 'error', '-show_entries', 'format=duration',
                 '-of', 'default=noprint_wrappers=1:nokey=1', self.filepath],
                capture_output=True,
                text=True,
                timeout=2
            )
            if result.returncode == 0:
                duration = float(result.stdout.strip())
                return duration
        except:
            pass
        return None
    
    def load(self):
        try:
            # Try ffprobe first (faster)
            duration = self.get_duration_ffprobe()
            
            # Load with pygame
            self.sound = pygame.mixer.Sound(self.filepath)
            
            # Use ffprobe duration if available, otherwise pygame
            if duration:
                self.duration = duration
            else:
                self.duration = self.sound.get_length()
            
            if self.duration < 5.0:
                self.loop_enabled = False
            self.is_loaded = True
            return True
        except Exception as e:
            print(f"Error loading {self.filepath}: {e}")
            return False
    
    def play(self):
        if self.sound and self.is_loaded:
            loops = -1 if self.loop_enabled else 0
            channel = self.sound.play(loops=loops)
            if channel:
                channel.set_volume(self.volume)
                self.channels.append(channel)
                self.start_times.append(time.time())
                self.is_paused = False
    
    def pause_all(self):
        if self.channels:
            self.pause_position = self.get_position()
            for channel in filter(None, self.channels):
                channel.pause()
            self.is_paused = True
    
    def unpause_all(self):
        if self.is_paused:
            for channel in filter(None, self.channels):
                channel.unpause()
            self.is_paused = False
    
    def stop(self):
        if self.channels:
            channel = self.channels.pop()
            if self.start_times:
                self.start_times.pop()
            if channel:
                channel.fadeout(500)
    
    def stop_all(self):
        for channel in filter(None, self.channels):
            channel.fadeout(500)
        threading.Timer(0.6, self._clear_channels).start()
    
    def _clear_channels(self):
        self.channels.clear()
        self.start_times.clear()
    
    def set_loop(self, enabled):
        self.loop_enabled = enabled
    
    def get_play_count(self):
        self.channels = list(filter(lambda ch: ch and ch.get_busy(), self.channels))
        if len(self.start_times) > len(self.channels):
            self.start_times = self.start_times[:len(self.channels)]
        return len(self.channels)
    
    def is_playing(self):
        return self.get_play_count() > 0
    
    def set_volume(self, vol):
        self.volume = vol
        for channel in filter(None, self.channels):
            channel.set_volume(vol)
    
    def get_position(self):
        if self.is_paused:
            return self.pause_position
        if self.channels and self.start_times and self.duration > 0:
            elapsed = time.time() - self.start_times[0]
            return elapsed % self.duration
        return 0


class ToolTip:
    def __init__(self, widget, text):
        self.widget = widget
        self.text = text
        self.tooltip_window = None
        self.widget.bind("<Enter>", self.show_tooltip)
        self.widget.bind("<Leave>", self.hide_tooltip)
    
    def show_tooltip(self, event=None):
        if self.tooltip_window or not self.text:
            return
        x = self.widget.winfo_rootx() + 20
        y = self.widget.winfo_rooty() + self.widget.winfo_height() + 5
        self.tooltip_window = tk.Toplevel(self.widget)
        self.tooltip_window.wm_overrideredirect(True)
        self.tooltip_window.wm_geometry(f"+{x}+{y}")
        label = tk.Label(self.tooltip_window, text=self.text, background="#ffffe0",
                        foreground="black", relief=tk.SOLID, borderwidth=1,
                        font=("Arial", 8), padx=5, pady=2)
        label.pack()
    
    def hide_tooltip(self, event=None):
        if self.tooltip_window:
            self.tooltip_window.destroy()
            self.tooltip_window = None


class AudioTrackWidget(tk.Frame):
    def __init__(self, parent, filepath, player_manager):
        super().__init__(parent, bg='#2b2b2b', relief=tk.RAISED, bd=1)
        self.filepath = filepath
        self.player_manager = player_manager
        self.player = AudioPlayer(filepath)
        self.has_ever_played = False
        self.play_start_time = None
        self.last_volume = 0
        self._create_widgets()
        threading.Thread(target=self._load_async, daemon=True).start()
    
    def _load_async(self):
        success = self.player.load()
        self.after(0, lambda: self._on_loaded(success))
    
    def _on_loaded(self, success):
        if success:
            self.play_btn.config(state='normal')
            self.pause_btn.config(state='normal')
            self.stop_btn.config(state='normal')
            self.loop_var.set(self.player.loop_enabled)
        else:
            if self in self.player_manager.track_widgets:
                self.player_manager.track_widgets.remove(self)
            self.player_manager.update_track_display()
            self.destroy()
    
    def _create_widgets(self):
        filename = os.path.basename(self.filepath)
        display_name = filename if len(filename) <= 43 else filename[:40] + "..."
        
        self.label = tk.Label(self, text=display_name, bg='#2b2b2b', fg='white',
                             font=('Arial', 10), anchor='w', width=38)
        self.label.grid(row=0, column=0, padx=3, sticky='w')
        ToolTip(self.label, self.filepath)
        
        self.loop_var = tk.BooleanVar(value=True)
        self.loop_check = tk.Checkbutton(self, variable=self.loop_var, command=self.toggle_loop,
                                        bg='#2b2b2b', fg='#4CAF50', selectcolor='#1b1b1b',
                                        activebackground='#2b2b2b', activeforeground='#4CAF50',
                                        bd=0, highlightthickness=0)
        self.loop_check.grid(row=0, column=1, padx=1)
        
        btn_config = {'width': 2, 'font': ('Arial', 8), 'bd': 1, 'padx': 0, 'pady': 0}
        
        self.play_btn = tk.Button(self, text="▶", command=self.play, bg='#4CAF50',
                                  fg='white', state='disabled', **btn_config)
        self.play_btn.grid(row=0, column=2, padx=1)
        
        self.pause_btn = tk.Button(self, text="⏸", command=self.toggle_pause_all,
                                   bg='#ff9800', fg='white', state='disabled', **btn_config)
        self.pause_btn.grid(row=0, column=3, padx=1)
        
        self.stop_btn = tk.Button(self, text="⏹", command=self.stop, bg='#f44336',
                                  fg='white', state='disabled', **btn_config)
        self.stop_btn.grid(row=0, column=4, padx=1)
        
        self.delete_btn = tk.Button(self, text="✕", command=self.delete_track,
                                    bg='#000000', fg='#888', **btn_config)
        self.delete_btn.grid(row=0, column=5, padx=1)
        
        self.volume_slider = tk.Scale(self, from_=0, to=100, orient=tk.HORIZONTAL,
                                     command=self.on_volume_change, bg='#3b3b3b',
                                     fg='white', highlightthickness=0, length=70,
                                     troughcolor='#1b1b1b', width=8)
        self.volume_slider.set(70)
        self.volume_slider.grid(row=0, column=6, padx=3)
        
        self.histogram_label = tk.Label(self, text="░░░░░░░░░░", bg='#2b2b2b',
                                       fg='#4CAF50', font=('Courier', 8, 'bold'), width=10)
        self.histogram_label.grid(row=0, column=7, padx=1)
        
        self.time_label = tk.Label(self, text="Loading...", bg='#2b2b2b',
                                  fg='#888', font=('Arial', 9), width=10)
        self.time_label.grid(row=0, column=8, padx=3)
        
        self.count_label = tk.Label(self, text="×0", bg='#2b2b2b',
                                   fg='#4CAF50', font=('Arial', 10, 'bold'), width=3)
        self.count_label.grid(row=0, column=9, padx=1)
        
        self.update_ui()
    
    def _format_time(self, seconds):
        minutes = int(seconds // 60)
        secs = int(seconds % 60)
        return f"{minutes}:{secs:02d}"
    
    def _get_color_for_state(self):
        """Determine color based on playing state"""
        play_count = self.player.get_play_count()
        current_volume = self.player.volume
        
        # Not playing, stopped, paused, or volume 0
        if play_count == 0 or self.player.is_paused or current_volume == 0:
            return '#66FF66'  # Bright green
        
        # Playing with volume > 0
        if play_count > 0 and current_volume > 0:
            # Check if just started or volume just increased from 0
            if self.play_start_time and self.last_volume == 0 and current_volume > 0:
                elapsed = time.time() - self.play_start_time
                if elapsed < 8:
                    # Bright yellow for first 8 seconds
                    return '#FFFF00'
                else:
                    # After 8 seconds, bright blue/marine
                    return '#00BFFF'
            else:
                # Normal playing - bright blue/marine
                return '#00BFFF'
        
        return 'white'  # Default
    
    def reset_color(self):
        """Reset label and time color to white"""
        self.label.config(fg='white')
        self.time_label.config(fg='#888')
        self.play_start_time = None
        self.last_volume = 0
        self.has_ever_played = False
    
    def play(self):
        if not self.player.is_loaded:
            return
        
        # Track when play was pressed and volume state
        if not self.player.is_playing() or self.last_volume == 0:
            self.play_start_time = time.time()
        
        self.player.play()
        self.player_manager.register_player(self.player)
        self.has_ever_played = True
    
    def toggle_pause_all(self):
        if not self.player.is_loaded:
            return
        if self.player.is_playing() and not self.player.is_paused:
            self.player.pause_all()
            self.pause_btn.config(text="▶")
        else:
            # When unpausing, track as new start if volume was 0
            if self.last_volume == 0 and self.player.volume > 0:
                self.play_start_time = time.time()
            self.player.unpause_all()
            self.pause_btn.config(text="⏸")
    
    def stop(self):
        self.player.stop()
    
    def delete_track(self):
        if self.player.is_playing():
            if not messagebox.askyesno("Delete Track",
                                      "This track is playing. Are you sure you want to remove it?"):
                return
        self.player.stop_all()
        if self in self.player_manager.track_widgets:
            self.player_manager.track_widgets.remove(self)
        self.player_manager.update_track_display()
        self.destroy()
    
    def toggle_loop(self):
        self.player.set_loop(self.loop_var.get())
    
    def on_volume_change(self, val):
        old_volume = self.player.volume
        new_volume = float(val) / 100.0
        
        # Track when volume increases from 0
        if old_volume == 0 and new_volume > 0 and self.player.is_playing():
            self.play_start_time = time.time()
        
        self.last_volume = old_volume
        self.player.set_volume(new_volume)
    
    def update_ui(self):
        if not self.winfo_exists():
            return
        
        play_count = self.player.get_play_count()
        
        self.count_label.config(
            text=f"×{play_count}" if play_count > 0 else "×0",
            fg='#4CAF50' if play_count > 0 else '#888'
        )
        
        if play_count > 0:
            level = self.player.volume * min(play_count * 0.4, 1.0)
            filled_blocks = int(level * 10)
            color = '#4CAF50' if filled_blocks <= 7 else '#FFC107' if filled_blocks <= 9 else '#F44336'
            bar = '█' * filled_blocks + '░' * (10 - filled_blocks)
            self.histogram_label.config(text=bar, fg=color)
        else:
            self.histogram_label.config(text='░░░░░░░░░░', fg='#333333')
        
        # Update colors based on state
        if self.has_ever_played:
            color = self._get_color_for_state()
            self.label.config(fg=color)
            if play_count > 0:
                self.time_label.config(fg=color)
        
        if self.player.is_loaded:
            if play_count > 0:
                pos = self.player.get_position()
                dur = self.player.duration
                time_str = f"{self._format_time(pos)}/{self._format_time(dur)}"
                self.time_label.config(text=time_str)
            else:
                dur = self.player.duration
                time_str = f"0:00/{self._format_time(dur)}"
                self.time_label.config(text=time_str)
                if not self.has_ever_played:
                    self.time_label.config(fg='#888')
        
        self.after(100, self.update_ui)


class MP3PlayerApp:
    SONGS_PER_COLUMN = 26
    MAX_VISIBLE_COLUMNS = 3
    
    def __init__(self, root):
        self.root = root
        self.root.title("MP3/WAV Multi-Player")
        self.root.geometry("1530x750")
        self.root.configure(bg='#1b1b1b')
        self.root.protocol("WM_DELETE_WINDOW", self.on_closing)
        
        pygame.mixer.init(frequency=22050, size=-16, channels=2, buffer=512)
        pygame.mixer.set_num_channels(64)
        
        self.players = []
        self.track_widgets = []
        self._create_ui()
    
    def _create_ui(self):
        # Menu Bar - Mac style (minimal)
        menubar = tk.Menu(self.root, bg='#1b1b1b', fg='white', 
                         activebackground='#333333', activeforeground='white',
                         bd=0, relief=tk.FLAT)
        self.root.config(menu=menubar)
        
        file_menu = tk.Menu(menubar, tearoff=0, bg='#2b2b2b', fg='white',
                           activebackground='#4CAF50', activeforeground='white',
                           bd=0)
        menubar.add_cascade(label="File", menu=file_menu)
        file_menu.add_command(label="Add Folder", command=self.load_folder, accelerator="Ctrl+O")
        file_menu.add_separator()
        file_menu.add_command(label="Stop All", command=self.stop_all, accelerator="Ctrl+S")
        file_menu.add_separator()
        file_menu.add_command(label="Exit", command=self.on_closing, accelerator="Ctrl+Q")
        
        # Status bar
        status_frame = tk.Frame(self.root, bg='#1b1b1b', pady=5)
        status_frame.pack(fill=tk.X)
        
        self.count_label = tk.Label(status_frame, text="Tracks: 0",
                                    bg='#1b1b1b', fg='white', font=('Arial', 10))
        self.count_label.pack(side=tk.RIGHT, padx=10)
        
        # Main container
        container = tk.Frame(self.root, bg='#1b1b1b')
        container.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)
        
        self.canvas = tk.Canvas(container, bg='#1b1b1b', highlightthickness=0)
        h_scrollbar = ttk.Scrollbar(container, orient="horizontal", command=self.canvas.xview)
        self.scrollable_frame = tk.Frame(self.canvas, bg='#1b1b1b')
        
        self.scrollable_frame.bind("<Configure>",
            lambda e: self.canvas.configure(scrollregion=self.canvas.bbox("all")))
        
        self.canvas.create_window((0, 0), window=self.scrollable_frame, anchor="nw")
        self.canvas.configure(xscrollcommand=h_scrollbar.set)
        
        self.canvas.pack(side="top", fill="both", expand=True)
        h_scrollbar.pack(side="bottom", fill="x")
        self.canvas.bind_all("<MouseWheel>",
                           lambda e: self.canvas.xview_scroll(int(-1 * (e.delta / 120)), "units"))
        
        # Keyboard shortcuts
        self.root.bind('<Control-o>', lambda e: self.load_folder())
        self.root.bind('<Control-s>', lambda e: self.stop_all())
        self.root.bind('<Control-q>', lambda e: self.on_closing())
    
    def load_folder(self):
        folder = filedialog.askdirectory(title="Select Folder with Audio Files")
        if not folder:
            return
        
        folder_path = Path(folder)
        audio_files = sorted(
            list(folder_path.glob("*.mp3")) + list(folder_path.glob("*.wav")),
            key=lambda p: p.name.lower()
        )
        
        existing_paths = {tw.filepath for tw in self.track_widgets}
        
        for audio_file in audio_files:
            filepath = str(audio_file)
            if filepath not in existing_paths:
                track_widget = AudioTrackWidget(self.scrollable_frame, filepath, self)
                self.track_widgets.append(track_widget)
        
        self.update_track_display()
    
    def update_track_display(self):
        for idx, track_widget in enumerate(self.track_widgets):
            column = idx // self.SONGS_PER_COLUMN
            row = idx % self.SONGS_PER_COLUMN
            track_widget.grid(row=row, column=column, sticky='ew', padx=2, pady=0)
        self.count_label.config(text=f"Tracks: {len(self.track_widgets)}")
    
    def register_player(self, player):
        if player not in self.players:
            self.players.append(player)
    
    def stop_all(self):
        if messagebox.askyesno("Stop All", "Stop all playing tracks?"):
            for widget in self.track_widgets:
                widget.player.stop_all()
                widget.reset_color()  # Reset colors to white
            self.players.clear()
            threading.Timer(0.7, pygame.mixer.stop).start()
    
    def on_closing(self):
        if messagebox.askokcancel("Quit", "Close application?"):
            for widget in self.track_widgets:
                widget.player.stop_all()
            pygame.mixer.quit()
            self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    app = MP3PlayerApp(root)
    root.mainloop()
