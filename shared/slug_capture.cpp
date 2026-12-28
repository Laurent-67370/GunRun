// SPDX-License-Identifier: GPL-3.0-only
// slug_capture.h: the encoding thread, the MP4 files, the last 30 seconds and the screenshots.
// The way the H.264, AAC and MP4 encoders are used is neogecomp's port/video_record.cpp (GPL-3.0, Tommy McLeroy):
// minih264 and minimp4 (CC0), FAAC (LGPL-2.1-or-later).
//
// Each picture is encoded once; what comes out goes to the video being written, to the last 30 seconds, or to both. The
// game's thread only copies the small picture and the sound. Should the encoder fall behind, pictures are left out (the
// one before stays longer) and the sound is all kept: less smooth, never late, and the game never waits.
#include "slug_capture.h"
#include "slug_sound.h"

extern "C" {
#include "faac.h"
#include "minih264e.h"
#include "minimp4.h"
}

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include <fcntl.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <io.h>
#include <sys/stat.h>
#else
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <pthread/qos.h>
#endif

namespace {
namespace fs = std::filesystem;
constexpr double kFps = 12000000.0 / 202752; // The Neo Geo's: 59.1856
constexpr double kSoundIn = 8000000.0 / 144; // The YM2610's: 55,555.6
constexpr double kPi = 3.14159265358979323846;
constexpr int kRate = 48000; // The video's
constexpr int kTimes = SLUG_CAP_TIMES;
constexpr size_t kMostWaiting = 90;    // pictures waiting for the encoder: a second and a half
constexpr double kSlack = 1500;        // Of the board's samples: a frame and a half
constexpr int kKeyEvery = 120;         // frames between places a player can jump to
constexpr int kQuantizer = 20;         // The same for every picture: the pixels stay sharp blocks
constexpr uint32_t kSoundBits = 96000; // A second, for each channel
constexpr uint64_t kLastFrames = static_cast<uint64_t>(30 * kFps + 1);
// A file this large is ended and another begun: some disks take 4 GB at most
uint64_t kFull = 3500ull << 20;
constexpr uint64_t kRoom = 200ull << 20; // With less left on the disk a video ends by itself
// Kept beside a video for its index, should the disk fill up all the same
constexpr size_t kReserve = 16u << 20;

void Lower() { // This thread after the game's own
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
#elif defined(__APPLE__)
    pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
#else
    setpriority(PRIO_PROCESS, static_cast<id_t>(syscall(SYS_gettid)), 5);
#endif
}

fs::path PathOf(const std::string &s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string TextOf(const fs::path &p) {
    const std::u8string s = p.u8string();
    return std::string(s.begin(), s.end());
}

// ---- notes for the screen, from any thread
std::mutex g_noteLock;
std::deque<std::string> g_notes;

void Say(const std::string &words) {
    fprintf(stderr, "capture: %s\n", words.c_str());
    std::lock_guard<std::mutex> hold(g_noteLock);
    g_notes.push_back(words);
}

// ---- names
std::string g_folder, g_game;
bool g_redLow = false;
std::mutex g_nameLock;
std::set<std::string> g_given; // names given out, though the file isn't there yet

bool Folder() {
    std::error_code error;
    fs::create_directories(PathOf(g_folder), error);
    return fs::is_directory(PathOf(g_folder), error);
}

std::string Name(const char *end) {
    std::lock_guard<std::mutex> hold(g_nameLock);
    char stamp[32] = "";
    const std::time_t now = std::time(nullptr);
    if (const std::tm *local = std::localtime(&now)) {
        std::strftime(stamp, sizeof stamp, "%Y-%m-%d %H.%M.%S", local);
    }
    const std::string base = g_folder + "/" + g_game + " " + stamp;
    std::string name = base + end;
    std::error_code error;
    for (int n = 2; g_given.count(name) || fs::exists(PathOf(name), error); n++) {
        name = base + " (" + std::to_string(n) + ")" + end;
    }
    g_given.insert(name);
    return name;
}

// ---- a file whose writing may fail: written in pieces of a megabyte, and with something kept back for its end
#ifdef SLUG_CAP_TEST
// checks: SLUG_CAP_LIMIT=bytes, a disk with that much left; SLUG_CAP_FREE=bytes, what it says is free; SLUG_CAP_FULL
long long g_limit = -1;
long long g_used = 0, g_free = -1;
// SLUG_CAP_MS: the time from the top of a frame to when it was handed over, at the game's own pace; said at the end
std::chrono::steady_clock::time_point g_top, g_next;
std::vector<double> g_ms;

void Timed() {
    if (g_top != std::chrono::steady_clock::time_point())
        g_ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - g_top).count());
    g_top = {};
}
#endif
class Out {
public:
    ~Out() { Close(); }

    bool Open(const std::string &path) {
        m_path = path;
        m_fd = OpenRaw(path);
        if (m_fd < 0) return false;
        m_room = OpenRaw(path + ".room");
        if (m_room >= 0) { // really taken from the disk, so really written
            const std::vector<char> zero(1u << 20, 1);
            for (size_t n = 0; n < kReserve; n += zero.size())
                if (!Raw(m_room, zero.data(), zero.size())) {
                    Release();
                    break;
                }
        }
        return true;
    }

    bool At(int64_t offset, const void *data, size_t size) {
        if (offset != m_at + static_cast<int64_t>(m_buffer.size())) {
            if (!Flush()) return false;
            m_at = offset;
        }
        const char *from = static_cast<const char *>(data);
        m_buffer.insert(m_buffer.end(), from, from + size);
        return m_buffer.size() < (1u << 20) || Flush();
    }

    bool Flush() {
        if (m_buffer.empty()) return true;
        if (!Put()) {
            m_short = true; // The disk is full: what was kept back is let go, and it goes on to the end from there
            Release();
            if (!Put()) return false;
        }
        m_at += static_cast<int64_t>(m_buffer.size());
        m_buffer.clear();
        return true;
    }

    bool Short() const { return m_short; }

    int64_t Size() const { return m_at + static_cast<int64_t>(m_buffer.size()); }

    bool Close() {
        bool ok = m_fd >= 0 && Flush();
        Release();
        if (m_fd >= 0) ok = CloseRaw(m_fd) == 0 && ok;
        m_fd = -1;
        return ok;
    }

private:
#ifdef _WIN32
    static int OpenRaw(const std::string &path) {
        return _wopen(PathOf(path).c_str(), _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE);
    }

    static int CloseRaw(int fd) { return _close(fd); }

    static long long WriteRaw(int fd, const char *p, size_t n) { return _write(fd, p, static_cast<unsigned>(n)); }

    static bool Seek(int fd, int64_t to) { return _lseeki64(fd, to, SEEK_SET) == to; }
#else
    static int OpenRaw(const std::string &path) { return ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644); }

    static int CloseRaw(int fd) { return ::close(fd); }

    static long long WriteRaw(int fd, const char *p, size_t n) { return ::write(fd, p, n); }

    static bool Seek(int fd, int64_t to) { return ::lseek(fd, to, SEEK_SET) == to; }
#endif
    static bool Raw(int fd, const char *p, size_t n) {
#ifdef SLUG_CAP_TEST
        if (g_limit >= 0 && g_used + static_cast<long long>(n) > g_limit) return false;
        g_used += static_cast<long long>(n);
#endif
        while (n) {
            const long long did = WriteRaw(fd, p, n);
            if (did <= 0) return false;
            p += did;
            n -= static_cast<size_t>(did);
        }
        return true;
    }

    bool Put() { return Seek(m_fd, m_at) && Raw(m_fd, m_buffer.data(), m_buffer.size()); }

    void Release() {
        if (m_room < 0) return;
        CloseRaw(m_room);
        m_room = -1;
        std::error_code error;
        fs::remove(PathOf(m_path + ".room"), error);
#ifdef SLUG_CAP_TEST
        g_used -= kReserve;
#endif
    }

    std::string m_path;
    std::vector<char> m_buffer;
    int m_fd = -1, m_room = -1;
    int64_t m_at = 0;
    bool m_short = false;
};

int WriteAt(int64_t offset, const void *data, size_t size, void *token) {
    return !static_cast<Out *>(token)->At(offset, data, size);
}

// ---- what a frame, or a few whose pictures were left out, is once encoded
struct Coded {
    std::vector<uint8_t> video;
    bool key = false;
    int frames = 0;
    int64_t sound = 0;          // The first of its sound's frames, counted at kRate since the encoder began
    std::vector<int16_t> heard; // Two channels at kRate
    uint64_t at = 0;            // The frames before it, counted likewise
};

using CodedPtr = std::shared_ptr<const Coded>;

// ---- one MP4 file, written as NAME.part and named NAME once it is whole
class File {
public:
    ~File() {
        if (m_mux) Finish();
    }

    bool Open(const std::string &name, int width, int height) {
        m_name = name;
        if (!m_out.Open(name + ".part")) return false;
        const auto fail = [&] {
            if (m_faac) faac_encoder_close(&m_faac);
            if (m_mux) MP4E_close(m_mux);
            m_mux = nullptr;
            m_out.Close();
            Remove();
            return false;
        };
        m_mux = MP4E_open(0, 0, &m_out, WriteAt);
        if (!m_mux || mp4_h26x_write_init(&m_writer, m_mux, width, height, 0) != MP4E_STATUS_OK) return fail();
        faac_params params;
        faac_params_init(&params, sizeof params);
        params.sample_rate = kRate;
        params.num_channels = 2;
        params.object_type = FAAC_OBJ_LOW;
        params.mpeg_version = FAAC_MPEG4;
        params.bit_rate = kSoundBits;
        params.input_format = FAAC_INPUT_16BIT;
        params.output_format = FAAC_STREAM_RAW;
        if (faac_encoder_open(&params, &m_faac) != FAAC_OK) return fail();
        faac_encoder_info info{};
        info.struct_size = sizeof info;
        faac_encoder_get_info(m_faac, &info);
        m_each = info.frame_samples;
        // A player has this much silence before the sound: as much is left out at its start, so it is in step
        m_trim = info.encoder_delay;
        m_packet.resize(info.max_output_bytes);
        const uint8_t *config = nullptr;
        uint32_t size = 0;
        faac_encoder_asc(m_faac, &config, &size);
        MP4E_track_t track{};
        track.object_type_indication = MP4_OBJECT_TYPE_AUDIO_ISO_IEC_14496_3;
        memcpy(track.language, "und", 4);
        track.track_media_kind = e_audio;
        track.time_scale = kRate;
        track.u.a.channelcount = 2;
        m_track = MP4E_add_track(m_mux, &track);
        return (m_track >= 0 && MP4E_set_dsi(m_mux, m_track, config, static_cast<int>(size)) == MP4E_STATUS_OK) ||
            fail();
    }

    // The first has to be a key picture; false: no more can be written
    bool Put(const Coded &c) {
        if (!m_begun) {
            m_begun = true;
            m_skip = static_cast<int64_t>(std::llround(c.at * (kRate / kFps))) + m_trim;
        }
        m_frames += static_cast<uint64_t>(c.frames);
        const uint64_t time = static_cast<uint64_t>(std::llround(m_frames * (90000.0 / kFps)));
        if (mp4_h26x_write_nal(&m_writer, c.video.data(), static_cast<int>(c.video.size()),
                static_cast<unsigned>(time - m_time)) != MP4E_STATUS_OK)
            return false;
        m_time = time;
        const int64_t have = static_cast<int64_t>(c.heard.size() / 2),
                      cut = std::clamp<int64_t>(m_skip - c.sound, 0, have);
        m_waiting.insert(m_waiting.end(), c.heard.begin() + cut * 2, c.heard.end());
        size_t used = 0;
        for (; m_waiting.size() - used >= m_each * 2; used += m_each * 2)
            if (!Sound(m_waiting.data() + used, m_each * 2)) return false;
        m_waiting.erase(m_waiting.begin(), m_waiting.begin() + static_cast<std::ptrdiff_t>(used));
        return !m_out.Short();
    }

    // The end: true, a whole file by its name
    bool Finish() {
        if (!m_waiting.empty()) Sound(m_waiting.data(), m_waiting.size());
        for (int n = 0; n < 8 && Sound(nullptr, 0) && m_written; n++) {
        }
        faac_encoder_close(&m_faac);
        bool ok = MP4E_close(m_mux) == MP4E_STATUS_OK && m_frames > 0;
        mp4_h26x_write_close(&m_writer);
        m_mux = nullptr;
        ok = m_out.Close() && ok;
        std::error_code error;
        if (ok) fs::rename(PathOf(m_name + ".part"), PathOf(m_name), error);
        if (!ok || error) Remove();
        return ok && !error;
    }

    int64_t Size() const { return m_out.Size(); }

    uint64_t Frames() const { return m_frames; }

    const std::string &Name() const { return m_name; }

private:
    bool Sound(const int16_t *from, size_t samples) {
        m_written = 0;
        if (faac_encoder_encode(m_faac, from, static_cast<uint32_t>(samples), m_packet.data(),
                static_cast<uint32_t>(m_packet.size()), &m_written) != FAAC_OK)
            return false;
        return !m_written ||
            MP4E_put_sample(m_mux, m_track, m_packet.data(), static_cast<int>(m_written), static_cast<int>(m_each),
                MP4E_SAMPLE_RANDOM_ACCESS) == MP4E_STATUS_OK;
    }

    void Remove() {
        std::error_code error;
        fs::remove(PathOf(m_name + ".part"), error);
    }

    Out m_out;
    std::string m_name;
    MP4E_mux_t *m_mux = nullptr;
    mp4_h26x_writer_t m_writer{};
    faac_encoder *m_faac = nullptr;
    int m_track = -1;
    uint32_t m_each = 1024, m_trim = 0, m_written = 0;
    std::vector<uint8_t> m_packet;
    std::vector<int16_t> m_waiting;
    bool m_begun = false;
    int64_t m_skip = 0;
    uint64_t m_frames = 0, m_time = 0;
};

// ---- the sound from the board's rate to the video's: a windowed sinc, 32 of the board's samples wide
class Resampler {
public:
    Resampler() {
        m_table.resize((kSteps + 1) * kTaps);
        const double cut = kRate / kSoundIn * 0.95;
        for (int s = 0; s <= kSteps; s++) {
            double sum = 0;
            for (int t = 0; t < kTaps; t++) {
                const double x = t - (kTaps / 2 - 1) - static_cast<double>(s) / kSteps, w = x / (kTaps / 2);
                const double window =
                    std::abs(w) >= 1 ? 0 : 0.42 + 0.5 * std::cos(kPi * w) + 0.08 * std::cos(2 * kPi * w);
                sum += m_table[s * kTaps + t] =
                    static_cast<float>((x == 0 ? cut : std::sin(kPi * cut * x) / (kPi * x)) * window);
            }
            for (int t = 0; t < kTaps; t++) m_table[s * kTaps + t] /= static_cast<float>(sum);
        }
        Clear();
    }

    void Clear() {
        m_in.assign((kTaps / 2 - 1) * 2, 0);
        m_at = 0;
    }

    void Put(const std::vector<int16_t> &sound) { m_in.insert(m_in.end(), sound.begin(), sound.end()); }

    size_t Take(std::vector<int16_t> &out, size_t most) {
        size_t made = 0;
        constexpr double step = kSoundIn / kRate;
        for (; made < most; made++, m_at += step) {
            const size_t from = static_cast<size_t>(m_at);
            if ((from + kTaps) * 2 > m_in.size()) break;
            const double part = (m_at - from) * kSteps;
            const int s = static_cast<int>(part);
            const float f = static_cast<float>(part - s), *a = &m_table[s * kTaps], *b = a + kTaps;
            float left = 0, right = 0;
            for (int t = 0; t < kTaps; t++) {
                const float k = a[t] + (b[t] - a[t]) * f;
                left += k * m_in[(from + t) * 2];
                right += k * m_in[(from + t) * 2 + 1];
            }
            for (float v : {left, right})
                out.push_back(static_cast<int16_t>(std::lround(std::clamp(v, -32768.0f, 32767.0f))));
        }
        const size_t gone = static_cast<size_t>(m_at);
        m_in.erase(m_in.begin(), m_in.begin() + static_cast<std::ptrdiff_t>(gone * 2));
        m_at -= gone;
        return made;
    }

private:
    static constexpr int kTaps = 32, kSteps = 256;
    std::vector<float> m_table;
    std::vector<int16_t> m_in;
    double m_at = 0;
};

// ---- minih264's helpers: its parts of a picture side by side
class Helpers {
public:
    explicit Helpers(int count) {
        for (int n = 0; n < count; n++) m_threads.emplace_back([this] { Work(); });
    }

    ~Helpers() {
        {
            std::lock_guard<std::mutex> hold(m_lock);
            m_end = true;
        }
        m_wake.notify_all();
        for (std::thread &t : m_threads) t.join();
    }

    static void Jobs(void *token, void (*job)(void *), void *data[], int count) {
        static_cast<Helpers *>(token)->Run(job, data, count);
    }

private:
    void Run(void (*job)(void *), void *data[], int count) {
        {
            std::lock_guard<std::mutex> hold(m_lock);
            m_job = job;
            m_data = data;
            m_next = 0;
            m_count = count;
            m_left = count;
        }
        m_wake.notify_all();
        std::unique_lock<std::mutex> hold(m_lock);
        while (One(hold)) {
        }
        m_done.wait(hold, [this] { return m_left == 0; });
    }

    bool One(std::unique_lock<std::mutex> &hold) {
        if (m_next >= m_count) return false;
        void *mine = m_data[m_next++];
        const auto job = m_job;
        hold.unlock();
        job(mine);
        hold.lock();
        if (--m_left == 0) m_done.notify_all();
        return true;
    }

    void Work() {
        Lower();
        std::unique_lock<std::mutex> hold(m_lock);
        for (;;) {
            m_wake.wait(hold, [this] { return m_end || m_next < m_count; });
            if (m_end) return;
            One(hold);
        }
    }

    std::vector<std::thread> m_threads;
    std::mutex m_lock;
    std::condition_variable m_wake, m_done;
    void (*m_job)(void *) = nullptr;
    void **m_data = nullptr;
    int m_next = 0, m_count = 0, m_left = 0;
    bool m_end = false;
};

// ---- H.264
class Encoder {
public:
    bool Fits(int columns, int rows) const { return m_encoder && columns == m_columns && rows == m_rows; }

    bool Open(int columns, int rows) {
        m_encoder = nullptr;
        m_columns = columns, m_rows = rows;
        m_width = columns * kTimes & ~1, m_height = rows * kTimes & ~1;
        H264E_create_param_t create{};
        create.width = m_width;
        create.height = m_height;
        create.gop = 0; // The key pictures are asked for
        create.const_input_flag = 1;
        create.enableNEON = 1;
        create.num_layers = 1;
        const int cores = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
        create.max_threads = std::min(4, cores > 2 ? cores - 1 : 1);
        if (create.max_threads > 1) {
            if (!m_helpers) m_helpers = std::make_unique<Helpers>(create.max_threads - 1);
            create.token = m_helpers.get();
            create.run_func_in_thread = Helpers::Jobs;
        }
        int persist = 0, scratch = 0;
        if (H264E_sizeof(&create, &persist, &scratch)) return false;
        m_persist.assign(static_cast<size_t>(persist) + 64, 0);
        m_scratch.assign(static_cast<size_t>(scratch) + 64, 0);
        const auto aligned = [](std::vector<uint8_t> &v) {
            return v.data() + (64 - reinterpret_cast<uintptr_t>(v.data()) % 64) % 64;
        };
        m_encoder = reinterpret_cast<H264E_persist_t *>(aligned(m_persist));
        m_work = reinterpret_cast<H264E_scratch_t *>(aligned(m_scratch));
        if (H264E_init(m_encoder, &create)) {
            m_encoder = nullptr;
            return false;
        }
        m_stride = (m_width + 15) & ~15; // minih264's SSE2 and NEON code takes lines of a multiple of 16
        m_y.assign(static_cast<size_t>(m_stride) * ((m_height + 15) & ~15), 16);
        m_u.assign(m_y.size() / 4, 128);
        m_v.assign(m_y.size() / 4, 128);
        return true;
    }

    int Width() const { return m_width; }

    int Height() const { return m_height; }

    bool Encode(const std::vector<uint32_t> &pixels, bool key, std::vector<uint8_t> &out) {
        Planes(pixels);
        H264E_io_yuv_t planes{};
        planes.yuv[0] = m_y.data(), planes.yuv[1] = m_u.data(), planes.yuv[2] = m_v.data();
        planes.stride[0] = m_stride, planes.stride[1] = planes.stride[2] = m_stride / 2;
        H264E_run_param_t run{};
        run.encode_speed = 2;
        run.frame_type = key ? H264E_FRAME_TYPE_KEY : H264E_FRAME_TYPE_P;
        run.qp_min = run.qp_max = kQuantizer;
        uint8_t *coded = nullptr;
        int size = 0;
        if (H264E_encode(m_encoder, m_work, &run, &planes, &coded, &size)) return false;
        out.assign(coded, coded + size);
        return true;
    }

private:
    // As H.264 takes it: BT.709 in the limited range, the colours at half the size each way. Each of the game's pixels
    // is kTimes x kTimes of the video's, so a line is made once and copied
    void Planes(const std::vector<uint32_t> &pixels) {
        const auto part = [](uint32_t p, int which) {
            return static_cast<int>(p >> (g_redLow ? 8 * which : 16 - 8 * which) & 0xFF);
        };
        std::vector<uint32_t> &px = m_line;
        for (int row = 0; row < m_rows; row++) {
            const uint32_t *from = &pixels[static_cast<size_t>(row) * m_columns];
            uint8_t *to = &m_y[static_cast<size_t>(row) * kTimes * m_stride];
            for (int x = 0; x < m_columns; x++) {
                const uint8_t y = static_cast<uint8_t>(
                    16 + ((47 * part(from[x], 0) + 157 * part(from[x], 1) + 16 * part(from[x], 2) + 128) >> 8));
                for (int k = 0; k < kTimes; k++) to[x * kTimes + k] = y;
            }
            for (int k = 1; k < kTimes; k++)
                memcpy(to + static_cast<size_t>(k) * m_stride, to, static_cast<size_t>(m_width));
        }
        px.resize(static_cast<size_t>(m_columns) * 3);
        const int H = m_height / 2, W = m_width / 2;
        int madeA = -1, madeB = -1;
        for (int y = 0; y < H; y++) {
            const int a = 2 * y / kTimes, b = (2 * y + 1) / kTimes; // The game's lines this one is of
            uint8_t *u = &m_u[static_cast<size_t>(y) * (m_stride / 2)],
                    *v = &m_v[static_cast<size_t>(y) * (m_stride / 2)];
            if (a == madeA && b == madeB) {
                memcpy(u, u - m_stride / 2, static_cast<size_t>(W));
                memcpy(v, v - m_stride / 2, static_cast<size_t>(W));
                continue;
            }
            madeA = a, madeB = b;
            const uint32_t *one = &pixels[static_cast<size_t>(a) * m_columns],
                           *two = &pixels[static_cast<size_t>(b) * m_columns];
            for (int x = 0; x < m_columns; x++)
                for (int c = 0; c < 3; c++)
                    px[static_cast<size_t>(x) * 3 + c] = static_cast<uint32_t>(part(one[x], c) + part(two[x], c));
            for (int x = 0; x < W; x++) {
                const uint32_t *p = &px[static_cast<size_t>(2 * x / kTimes) * 3],
                               *q = &px[static_cast<size_t>((2 * x + 1) / kTimes) * 3];
                const int r = static_cast<int>(p[0] + q[0]), g = static_cast<int>(p[1] + q[1]),
                          l = static_cast<int>(p[2] + q[2]);
                u[x] = static_cast<uint8_t>(std::clamp(128 + ((-26 * r - 87 * g + 113 * l + 512) >> 10), 16, 240));
                v[x] = static_cast<uint8_t>(std::clamp(128 + ((113 * r - 102 * g - 11 * l + 512) >> 10), 16, 240));
            }
        }
    }

    std::unique_ptr<Helpers> m_helpers;
    std::vector<uint8_t> m_persist, m_scratch, m_y, m_u, m_v;
    std::vector<uint32_t> m_line;
    H264E_persist_t *m_encoder = nullptr;
    H264E_scratch_t *m_work = nullptr;
    int m_columns = 0, m_rows = 0, m_width = 0, m_height = 0, m_stride = 0;
};

// ---- the thread
struct Job {
    enum Kind { Picture, Begin, End, Last, Forget } kind = Picture;

    std::vector<uint32_t> pixels;
    int columns = 0, rows = 0, frames = 1;
    bool first = false; // The first after a time without
    std::vector<int16_t> sound;
};

class Recorder {
public:
    ~Recorder() { Close(); }

    std::atomic<bool> recording{false};
    std::atomic<uint64_t> frames{0}, dropped{0};
    std::atomic<bool> waiting{false};

    void Ask(Job::Kind kind) {
        Job job;
        job.kind = kind;
        Push(std::move(job));
    }

    void Picture(const uint32_t *pixels, int columns, int rows, int stride, const int16_t *sound, size_t count,
        int times, bool first) {
        std::unique_lock<std::mutex> hold(m_lock);
        if (waiting) m_taken.wait(hold, [this] { return m_pictures < kMostWaiting; });
        if (m_pictures >= kMostWaiting && !m_jobs.empty() && m_jobs.back().kind == Job::Picture) {
            Job &last = m_jobs.back(); // behind: this picture left out, the one before shown for it too
            last.frames += times;
            last.sound.insert(last.sound.end(), sound, sound + count * 2);
            dropped++;
            return;
        }
        Job job;
        if (!m_spare.empty()) {
            job = std::move(m_spare.back());
            m_spare.pop_back();
        }
        hold.unlock(); // The copying needs no lock: only this thread puts pictures in
        job.kind = Job::Picture, job.frames = times, job.columns = columns, job.rows = rows, job.first = first;
        job.pixels.resize(static_cast<size_t>(columns) * rows);
        for (int y = 0; y < rows; y++)
            memcpy(&job.pixels[static_cast<size_t>(y) * columns], pixels + static_cast<size_t>(y) * stride,
                static_cast<size_t>(columns) * 4);
        job.sound.assign(sound, sound + count * 2);
        Push(std::move(job));
    }

    void Close() {
        if (!m_thread.joinable()) return;
        {
            std::lock_guard<std::mutex> hold(m_lock);
            m_ending = true;
        }
        m_wake.notify_one();
        m_thread.join();
    }

private:
    void Push(Job job) {
        {
            std::lock_guard<std::mutex> hold(m_lock);
            m_pictures += job.kind == Job::Picture;
            m_jobs.push_back(std::move(job));
            if (!m_thread.joinable()) m_thread = std::thread([this] { Run(); });
        }
        m_wake.notify_one();
    }

    void Run() {
        Lower();
        for (;;) {
            Job job;
            {
                std::unique_lock<std::mutex> hold(m_lock);
                m_wake.wait(hold, [this] { return m_ending || !m_jobs.empty(); });
                if (m_jobs.empty()) break;
                job = std::move(m_jobs.front());
                m_jobs.pop_front();
                m_pictures -= job.kind == Job::Picture;
            }
            m_taken.notify_one();
            switch (job.kind) {
            case Job::Picture:
                Take(job);
                break;
            case Job::Begin:
                m_wanted = true;
                m_key = true;
                break;
            case Job::End:
                End(false);
                break;
            case Job::Last:
                Last();
                break;
            case Job::Forget:
                m_last.clear();
                m_lastFrames = 0;
                break;
            }
            if (job.kind == Job::Picture) {
                std::lock_guard<std::mutex> hold(m_lock);
                if (m_spare.size() < 4) m_spare.push_back(std::move(job));
            }
        }
        End(false);
        m_last.clear();
    }

    bool Begin() {
        m_wanted = false;
        m_file = std::make_unique<File>();
        const bool there = Folder();
        if (there && Free() < kRoom) {
            Say("NO VIDEO: THE DISK IS ALMOST FULL");
        } else if (!there || !m_file->Open(Name(".mp4"), m_encoder.Width(), m_encoder.Height())) {
            Say("NO VIDEO: THE FOLDER CAN'T BE WRITTEN TO");
        } else {
            m_checked = 0;
            return true;
        }
        m_file.reset();
        recording = false;
        return false;
    }

    // `full`: the disk; else the player, or the game's end
    void End(bool full) {
        const bool nothing = m_wanted && !m_file; // ended before a frame was run
        m_wanted = false;
        if (nothing) Say("NO VIDEO: NOTHING WAS PLAYED");
        if (!m_file) return;
        const double seconds = m_file->Frames() / kFps;
        const std::string name = TextOf(PathOf(m_file->Name()).filename());
        const bool whole = m_file->Finish();
        fprintf(stderr, "capture: %s %s, %.1f s, %llu pictures left out, sound put back in step %d times\n",
            whole ? "saved" : "NOT saved", name.c_str(), seconds, static_cast<unsigned long long>(dropped.load()),
            m_mended);
        m_mended = 0;
        m_file.reset();
        Say(!whole     ? "THE VIDEO COULDN'T BE SAVED"
                : full ? "DISK ALMOST FULL: THE VIDEO ENDS HERE, SAVED"
                       : "VIDEO SAVED");
    }

    static uint64_t Free() {
#ifdef SLUG_CAP_TEST
        if (g_free >= 0) return static_cast<uint64_t>(std::max(0ll, g_free - g_used));
#endif
        std::error_code error;
        const fs::space_info s = fs::space(PathOf(g_folder), error);
        return error ? ~0ull : s.available;
    }

    void Take(Job &job) {
        if (job.first) {
            m_key = true;
            m_resampler.Clear();
            m_ahead = 0;
            m_soundOut = static_cast<int64_t>(std::llround(m_frames * (kRate / kFps)));
            m_last.clear();
            m_lastFrames = 0;
        }
        if (!m_encoder.Fits(job.columns, job.rows)) { // Another size: what was being written ends, and a new one begins
            const bool on = m_file != nullptr;
            if (on) End(false);
            m_last.clear();
            m_lastFrames = 0;
            if (!m_encoder.Open(job.columns, job.rows)) {
                if (on || m_wanted) Say("NO VIDEO: THE ENCODER DOESN'T TAKE THIS PICTURE");
                m_wanted = false;
                recording = false;
                return;
            }
            m_wanted = m_wanted || on;
            m_key = true;
        }
        if (m_file && static_cast<uint64_t>(m_file->Size()) > kFull) { // The next file, from this picture on
            End(false);
            m_wanted = true;
        }
        if (m_wanted) m_key = true;
        auto c = std::make_shared<Coded>();
        c->key = m_key || m_sinceKey >= kKeyEvery;
        c->frames = job.frames;
        c->at = m_frames;
        if (!m_encoder.Encode(job.pixels, c->key, c->video)) {
            Say("THE VIDEO ENCODER FAILED");
            End(false);
            recording = false;
            m_encoder = Encoder();
            return;
        }
        m_key = false;
        m_sinceKey = c->key ? job.frames : m_sinceKey + job.frames;
        m_frames += static_cast<uint64_t>(job.frames);
        // In step for good: should the game ever hand over more or less sound than its frames are long, by more than a
        // frame's, the difference is left out or filled with silence at once, not carried on to the end
        m_ahead += static_cast<double>(job.sound.size() / 2) - job.frames * (kSoundIn / kFps);
        if (m_ahead > kSlack) {
            const size_t out = std::min(job.sound.size() / 2, static_cast<size_t>(m_ahead));
            job.sound.erase(job.sound.begin(), job.sound.begin() + static_cast<std::ptrdiff_t>(out * 2));
            m_ahead -= static_cast<double>(out);
            m_mended++;
        } else if (m_ahead < -kSlack) {
            const size_t in = static_cast<size_t>(-m_ahead);
            job.sound.insert(job.sound.begin(), in * 2, 0);
            m_ahead += static_cast<double>(in);
            m_mended++;
        }
        m_resampler.Put(job.sound);
        c->sound = m_soundOut;
        const int64_t due = static_cast<int64_t>(std::llround(m_frames * (kRate / kFps)));
        m_soundOut += static_cast<int64_t>(
            m_resampler.Take(c->heard, static_cast<size_t>(std::max<int64_t>(0, due - m_soundOut))));
        if (keep) {
            m_last.push_back(c);
            m_lastFrames += static_cast<uint64_t>(c->frames);
            for (;;) { // whole groups from a key picture on, while the rest is still long enough
                size_t next = 1;
                uint64_t group = static_cast<uint64_t>(m_last.front()->frames);
                while (next < m_last.size() && !m_last[next]->key)
                    group += static_cast<uint64_t>(m_last[next++]->frames);
                if (next >= m_last.size() || m_lastFrames - group < kLastFrames) break;
                m_last.erase(m_last.begin(), m_last.begin() + static_cast<std::ptrdiff_t>(next));
                m_lastFrames -= group;
            }
        }
        if (m_wanted && !Begin()) return;
        if (!m_file) return;
        m_checked += job.frames;
        const bool full = !m_file->Put(*c) || (m_checked >= 60 && (m_checked = 0, Free() < kRoom));
        frames += static_cast<uint64_t>(job.frames);
        if (full) {
            End(true);
            recording = false;
        }
    }

    void Last() {
        if (m_last.empty()) return Say("NOTHING PLAYED YET TO SAVE");
        const std::vector<CodedPtr> all(m_last.begin(), m_last.end());
        File file;
        if (!Folder() || !file.Open(Name(" last 30 seconds.mp4"), m_encoder.Width(), m_encoder.Height()))
            return Say("NOT SAVED: THE FOLDER CAN'T BE WRITTEN TO");
        bool all_in = true;
        for (const CodedPtr &c : all)
            if (!file.Put(*c)) {
                all_in = false;
                break;
            }
        Say(!file.Finish() ? "THE LAST 30 SECONDS COULDN'T BE SAVED"
                : all_in   ? "LAST 30 SECONDS SAVED"
                           : "DISK FULL: ONLY A PART WAS SAVED");
    }

public:
    std::atomic<bool> keep{false};

private:
    std::thread m_thread;
    std::mutex m_lock;
    std::condition_variable m_wake, m_taken;
    std::deque<Job> m_jobs;
    std::vector<Job> m_spare;
    size_t m_pictures = 0;
    bool m_ending = false;
    // The thread's own
    Encoder m_encoder;
    Resampler m_resampler;
    std::unique_ptr<File> m_file;
    std::deque<CodedPtr> m_last;
    uint64_t m_lastFrames = 0, m_frames = 0;
    int64_t m_soundOut = 0;
    double m_ahead = 0;
    int m_mended = 0; // times it had to be
    int m_sinceKey = 0, m_checked = 0;
    bool m_wanted = false, m_key = true;
};

Recorder &Rec() {
    static Recorder recorder;
    return recorder;
}

bool g_before = false; // The frame before was handed over

// ---- PNG: every line against the one above, packed with deflate's fixed codes (enough for a picture made of blocks)
class Deflate {
public:
    std::vector<uint8_t> out{0x78, 0x01};

    void Pack(const std::vector<uint8_t> &in) {
        Bits(1, 1), Bits(1, 2);
        std::vector<int> seen(1u << 15, -1);
        for (size_t i = 0; i < in.size();) {
            size_t length = 0;
            int back = 0;
            if (i + 4 <= in.size()) {
                uint32_t k;
                memcpy(&k, &in[i], 4);
                int &slot = seen[k * 2654435761u >> 17];
                if (slot >= 0 && i - static_cast<size_t>(slot) <= 32768) {
                    while (length < 258 && i + length < in.size() &&
                        in[static_cast<size_t>(slot) + length] == in[i + length])
                        length++;
                    back = static_cast<int>(i) - slot;
                }
                slot = static_cast<int>(i);
            }
            if (length < 4) {
                Letter(in[i++]);
                continue;
            }
            Match(static_cast<int>(length), back);
            i += length;
        }
        Letter(256);
        if (m_count) Bits(0, 8 - m_count % 8);
        uint32_t a = 1, b = 0;
        for (size_t i = 0; i < in.size(); i++) a = (a + in[i]) % 65521, b = (b + a) % 65521;
        for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<uint8_t>((b << 16 | a) >> s));
    }

private:
    void Bits(uint32_t v, int n) {
        m_bits |= static_cast<uint64_t>(v) << m_count;
        for (m_count += n; m_count >= 8; m_count -= 8, m_bits >>= 8) out.push_back(static_cast<uint8_t>(m_bits));
    }

    void Code(uint32_t v, int n) { // A code goes in from its top bit
        uint32_t r = 0;
        for (int i = 0; i < n; i++) r |= (v >> i & 1) << (n - 1 - i);
        Bits(r, n);
    }

    void Letter(int v) {
        if (v < 144)
            Code(static_cast<uint32_t>(0x30 + v), 8);
        else if (v < 256)
            Code(static_cast<uint32_t>(0x190 + v - 144), 9);
        else if (v < 280)
            Code(static_cast<uint32_t>(v - 256), 7);
        else
            Code(static_cast<uint32_t>(0xC0 + v - 280), 8);
    }

    void Match(int length, int back) {
        static const int lb[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99,
            115, 131, 163, 195, 227, 258};
        static const int le[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        int k = 28;
        while (lb[k] > length) k--;
        Letter(257 + k);
        Bits(static_cast<uint32_t>(length - lb[k]), le[k]);
        int d = 0, base = 1, extra = 0;
        while (d < 29) {
            const int e = d < 2 ? 0 : d / 2 - 1;
            if (back < base + (1 << e)) {
                extra = e;
                break;
            }
            base += 1 << e;
            d++;
            extra = d < 2 ? 0 : d / 2 - 1;
        }
        Code(static_cast<uint32_t>(d), 5);
        Bits(static_cast<uint32_t>(back - base), extra);
    }

    uint64_t m_bits = 0;
    int m_count = 0;
};

uint32_t Crc(const uint8_t *p, size_t n) {
    static const std::vector<uint32_t> table = [] {
        std::vector<uint32_t> t(256);
        for (uint32_t i = 0; i < 256; i++) {
            t[i] = i;
            for (int k = 0; k < 8; k++) t[i] = t[i] & 1 ? 0xEDB88320u ^ t[i] >> 1 : t[i] >> 1;
        }
        return t;
    }();
    uint32_t c = ~0u;
    while (n--) c = table[(c ^ *p++) & 255] ^ c >> 8;
    return ~c;
}

std::vector<uint8_t> Png(const std::vector<uint32_t> &pixels, int columns, int rows) {
    const int w = columns * kTimes, h = rows * kTimes;
    std::vector<uint8_t> raw, line(static_cast<size_t>(w) * 3), above(line.size(), 0);
    raw.reserve((line.size() + 1) * h);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const uint32_t p = pixels[static_cast<size_t>(y / kTimes) * columns + x / kTimes];
            for (int c = 0; c < 3; c++)
                line[static_cast<size_t>(x) * 3 + c] = static_cast<uint8_t>(p >> (g_redLow ? 8 * c : 16 - 8 * c));
        }
        raw.push_back(y ? 2 : 0);
        for (size_t i = 0; i < line.size(); i++) raw.push_back(static_cast<uint8_t>(line[i] - above[i]));
        above.swap(line);
    }
    Deflate packed;
    packed.Pack(raw);
    std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    const auto four = [&out](uint32_t v) {
        for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<uint8_t>(v >> s));
    };
    const auto chunk = [&](const char *kind, const std::vector<uint8_t> &body) {
        four(static_cast<uint32_t>(body.size()));
        const size_t from = out.size();
        out.insert(out.end(), kind, kind + 4);
        out.insert(out.end(), body.begin(), body.end());
        four(Crc(&out[from], out.size() - from));
    };
    std::vector<uint8_t> head;
    for (int v : {w, h})
        for (int s = 24; s >= 0; s -= 8) head.push_back(static_cast<uint8_t>(v >> s));
    for (int v : {8, 2, 0, 0, 0}) head.push_back(static_cast<uint8_t>(v));
    chunk("IHDR", head);
    chunk("IDAT", packed.out);
    chunk("IEND", {});
    return out;
}

std::mutex g_shotLock;
std::vector<std::thread> g_shots;

void WriteShot(std::vector<uint32_t> pixels, int columns, int rows) {
    Lower();
    const std::vector<uint8_t> png = Png(pixels, columns, rows);
    bool ok = false;
    if (Folder()) {
        const std::string name = Name(".png");
        std::error_code error;
#ifdef _WIN32
        FILE *file = _wfopen(PathOf(name + ".part").c_str(), L"wb");
#else
        FILE *file = fopen((name + ".part").c_str(), "wb");
#endif
        if (file) {
            ok = fwrite(png.data(), 1, png.size(), file) == png.size();
            ok = fclose(file) == 0 && ok;
            if (ok) {
                fs::rename(PathOf(name + ".part"), PathOf(name), error);
                ok = !error;
            }
            if (!ok) fs::remove(PathOf(name + ".part"), error);
        }
    }
    Say(ok ? "SCREENSHOT SAVED" : "NO SCREENSHOT: THE FOLDER CAN'T BE WRITTEN TO");
}
} // namespace

extern "C" {
void cap_init(const char *folder, const char *game, int red_low) {
    g_folder = folder && *folder ? folder : ".";
#ifdef _WIN32
    if (const wchar_t *e = _wgetenv(L"SLUG_CAPTURES"); e && *e) g_folder = TextOf(fs::path(e));
#else
    if (const char *e = getenv("SLUG_CAPTURES"); e && *e) g_folder = e;
#endif
    g_game = game;
    g_redLow = red_low != 0;
#ifdef SLUG_CAP_TEST
    if (const char *e = getenv("SLUG_CAP_LIMIT")) g_limit = atoll(e);
    if (const char *e = getenv("SLUG_CAP_FREE")) g_free = atoll(e);
    if (getenv("SLUG_CAP_WAIT")) cap_wait(1);
    if (const char *e = getenv("SLUG_CAP_FULL")) kFull = static_cast<uint64_t>(atoll(e));
#endif
}

void cap_wait(int on) { Rec().waiting = on != 0; }

void cap_keep(int on) {
    if (Rec().keep == (on != 0)) return;
    Rec().keep = on != 0;
    if (!on) Rec().Ask(Job::Forget);
}

int cap_idle(void) { return !Rec().recording && !Rec().keep; }

void cap_frame(const uint32_t *pixels, int width, int height, int stride, const int16_t *sound, size_t frames,
    int times, int filter) {
    if (cap_idle()) {
        g_before = false;
#ifdef SLUG_CAP_TEST
        Timed();
#endif
        return;
    }
    /* The videos' own filter, never the speakers' one: both remember what they last heard */
    static slug::SoundFilter soundFilter;
    static std::vector<int16_t> heard;
    if (!g_before) soundFilter = {};
    heard.assign(sound, sound + frames * 2);
    soundFilter.Apply(heard.data(), heard.size(), filter, static_cast<uint32_t>(kSoundIn), 2);
    Rec().Picture(pixels, width, height, stride, heard.data(), frames, times, !g_before);
    g_before = true;
#ifdef SLUG_CAP_TEST
    Timed();
#endif
}

void cap_video(void) {
    if (Rec().recording) {
        Rec().recording = false;
        Rec().Ask(Job::End);
        return;
    }
    Rec().frames = 0;
    Rec().dropped = 0;
    Rec().recording = true;
    Rec().Ask(Job::Begin);
}

int cap_recording(void) { return Rec().recording; }

int cap_seconds(void) { return static_cast<int>(Rec().frames / kFps); }

void cap_last(void) {
    if (!Rec().keep) return Say("FIRST TURN ON: INSTANT REPLAY");
    Rec().Ask(Job::Last);
}

void cap_shot(const uint32_t *pixels, int width, int height, int stride) {
    std::vector<uint32_t> copy(static_cast<size_t>(width) * height);
    for (int y = 0; y < height; y++)
        memcpy(&copy[static_cast<size_t>(y) * width], pixels + static_cast<size_t>(y) * stride,
            static_cast<size_t>(width) * 4);
    std::lock_guard<std::mutex> hold(g_shotLock);
    if (g_shots.size() >= 4) {
        g_shots.front().join();
        g_shots.erase(g_shots.begin());
    }
    g_shots.emplace_back(WriteShot, std::move(copy), width, height);
}

int cap_script(long turn) {
#ifdef SLUG_CAP_TEST
    static const bool ms = getenv("SLUG_CAP_MS") != nullptr;
    if (ms) {
        g_next = std::max(g_next + std::chrono::microseconds(16896),
            std::chrono::steady_clock::now() - std::chrono::milliseconds(50));
        std::this_thread::sleep_until(g_next);
        g_top = std::chrono::steady_clock::now();
    }
    static const char *const kWhat[] = {"video", "last", "shot", "run", "play", "right", "left", "start"};
    static const char *const text = getenv("SLUG_CAP_DO");
    if (!text) return 0;
    static const std::string all = std::string(" ") + text + " ";
    int asked = 0;
    for (int n = 0; n < 8; n++)
        if (all.find(" " + std::to_string(turn) + ":" + kWhat[n] + " ") != std::string::npos) asked |= 1 << n;
    return asked;
#else
    (void)turn;
    return 0;
#endif
}

void cap_say(const char *words) { Say(words); }

const char *cap_note(void) {
    static std::string now;
    std::lock_guard<std::mutex> hold(g_noteLock);
    if (g_notes.empty()) return nullptr;
    now = g_notes.front();
    g_notes.pop_front();
    return now.c_str();
}

int cap_writable(void) {
    if (!Folder()) return 0;
    const fs::path test = PathOf(g_folder + "/.test");
#ifdef _WIN32
    FILE *file = _wfopen(test.c_str(), L"wb");
#else
    FILE *file = fopen(test.c_str(), "wb");
#endif
    if (!file) return 0;
    fclose(file);
    std::error_code error;
    fs::remove(test, error);
    return 1;
}

const char *cap_folder(void) {
    Folder();
    return g_folder.c_str();
}

void cap_end(void) {
#ifdef SLUG_CAP_TEST
    if (g_ms.size() > 700) {
        std::vector<double> t(g_ms.begin() + 600, g_ms.end());
        std::sort(t.begin(), t.end());
        fprintf(stderr, "capture: %zu frames, ms: median %.3f, 99%% %.3f, over 16.9: %zu\n", t.size(), t[t.size() / 2],
            t[t.size() * 99 / 100], static_cast<size_t>(t.end() - std::upper_bound(t.begin(), t.end(), 16.9)));
    }
#endif
    {
        std::lock_guard<std::mutex> hold(g_shotLock);
        for (std::thread &t : g_shots) t.join();
        g_shots.clear();
    }
    Rec().recording = false;
    Rec().Close();
}
}
