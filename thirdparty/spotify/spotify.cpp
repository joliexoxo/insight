#include "spotify/spotify.h"

#include <Windows.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <wrl/client.h>
#include <wrl/implements.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cwctype>
#include <mutex>
#include <thread>
#include <vector>

#pragma comment(lib, "WindowsApp.lib")
#pragma comment(lib, "Mmdevapi.lib")

namespace
{
    std::string to_utf8(const winrt::hstring &value)
    {
        if (value.empty()) return {};
        const int length = ::WideCharToMultiByte(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
        if (length <= 0) return {};
        std::string result(static_cast<std::size_t>(length), '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()), result.data(), length, nullptr, nullptr);
        return result;
    }

    std::wstring to_lower(std::wstring value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](wchar_t character) { return static_cast<wchar_t>(std::towlower(character)); });
        return value;
    }

    std::wstring to_wide(const std::string &value)
    {
        if (value.empty()) return {};
        const int length = ::MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0);
        if (length <= 0) return {};
        std::wstring result(static_cast<std::size_t>(length), L'\0');
        ::MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), result.data(), length);
        return result;
    }

    bool process_matches_source(DWORD process_id, const std::wstring &source)
    {
        if (process_id == 0 || source.empty()) return false;
        HANDLE process = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process_id);
        if (process == nullptr) return false;

        std::array<wchar_t, 32768> path{};
        DWORD length = static_cast<DWORD>(path.size());
        const bool resolved = ::QueryFullProcessImageNameW(process, 0, path.data(), &length) != FALSE;
        ::CloseHandle(process);
        if (!resolved || length == 0) return false;

        std::wstring executable(path.data(), length);
        const std::size_t slash = executable.find_last_of(L"\\/");
        if (slash != std::wstring::npos) executable.erase(0, slash + 1);
        executable = to_lower(std::move(executable));
        if (executable.ends_with(L".exe")) executable.resize(executable.size() - 4);
        return !executable.empty() && (source.find(executable) != std::wstring::npos || executable.find(source) != std::wstring::npos);
    }

    winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSession resolve_media_session(const std::string &source_filter = "spotify")
    {
        using namespace winrt::Windows::Media::Control;

        const auto manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
        const std::wstring filter = to_lower(to_wide(source_filter));
        for (const auto &candidate : manager.GetSessions())
        {
            const std::wstring source = to_lower(std::wstring(candidate.SourceAppUserModelId()));
            if (source.find(filter) != std::wstring::npos) return candidate;
        }
        return nullptr;
    }

    class session_meters
    {
        public:
            void resolve(const std::string &source_app)
            {
                using Microsoft::WRL::ComPtr;

                m_meters.clear();
                m_process = 0;
                const std::wstring source = to_lower(to_wide(source_app));
                if (source.empty()) return;

                ComPtr<IMMDeviceEnumerator> device_enumerator;
                if (FAILED(::CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(device_enumerator.GetAddressOf())))) return;

                ComPtr<IMMDeviceCollection> devices;
                if (FAILED(device_enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, devices.GetAddressOf()))) return;

                UINT device_count = 0;
                if (FAILED(devices->GetCount(&device_count))) return;
                for (UINT device_index = 0; device_index < device_count; ++device_index)
                {
                    ComPtr<IMMDevice> device;
                    if (FAILED(devices->Item(device_index, device.GetAddressOf()))) continue;

                    ComPtr<IAudioSessionManager2> manager;
                    if (FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_INPROC_SERVER, nullptr, reinterpret_cast<void **>(manager.GetAddressOf())))) continue;

                    ComPtr<IAudioSessionEnumerator> sessions;
                    if (FAILED(manager->GetSessionEnumerator(sessions.GetAddressOf()))) continue;

                    int session_count = 0;
                    if (FAILED(sessions->GetCount(&session_count))) continue;
                    for (int session_index = 0; session_index < session_count; ++session_index)
                    {
                        ComPtr<IAudioSessionControl> control;
                        if (FAILED(sessions->GetSession(session_index, control.GetAddressOf()))) continue;

                        AudioSessionState state = AudioSessionStateInactive;
                        if (FAILED(control->GetState(&state)) || state == AudioSessionStateExpired) continue;

                        ComPtr<IAudioSessionControl2> control2;
                        if (FAILED(control.As(&control2))) continue;

                        DWORD process_id = 0;
                        if (FAILED(control2->GetProcessId(&process_id)) || !process_matches_source(process_id, source)) continue;

                        ComPtr<IAudioMeterInformation> meter;
                        if (SUCCEEDED(control.As(&meter))) m_meters.push_back(std::move(meter));
                        if (m_process == 0) m_process = process_id;
                    }
                }
            }

            float peak() const
            {
                float maximum = 0.0f;
                for (const auto &meter : m_meters)
                {
                    float value = 0.0f;
                    if (SUCCEEDED(meter->GetPeakValue(&value))) maximum = (std::max)(maximum, value);
                }
                return std::clamp(maximum, 0.0f, 1.0f);
            }

            DWORD process() const { return m_process; }

        private:
            std::vector<Microsoft::WRL::ComPtr<IAudioMeterInformation>> m_meters;
            DWORD m_process = 0;
    };

    class activation_handler : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, Microsoft::WRL::FtmBase, IActivateAudioInterfaceCompletionHandler>
    {
        public:
            HANDLE done = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
            ~activation_handler() { if (done) ::CloseHandle(done); }
            STDMETHOD(ActivateCompleted)(IActivateAudioInterfaceAsyncOperation *) override
            {
                ::SetEvent(done);
                return S_OK;
            }
    };

    class spectrum_capture
    {
        public:
            static constexpr int fft_size = 2048;
            static constexpr int sample_rate = 48000;

            void open(DWORD process_id)
            {
                using Microsoft::WRL::ComPtr;
                close();
                if (process_id == 0) return;

                AUDIOCLIENT_ACTIVATION_PARAMS params{};
                params.ActivationType = AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
                params.ProcessLoopbackParams.TargetProcessId = process_id;
                params.ProcessLoopbackParams.ProcessLoopbackMode = PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
                PROPVARIANT variant{};
                variant.vt = VT_BLOB;
                variant.blob.cbSize = sizeof(params);
                variant.blob.pBlobData = reinterpret_cast<BYTE *>(&params);

                ComPtr<activation_handler> handler = Microsoft::WRL::Make<activation_handler>();
                ComPtr<IActivateAudioInterfaceAsyncOperation> operation;
                if (!handler || FAILED(::ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK, __uuidof(IAudioClient), &variant, handler.Get(), operation.GetAddressOf()))) return;
                if (::WaitForSingleObject(handler->done, 2000) != WAIT_OBJECT_0) return;

                HRESULT result = E_FAIL;
                ComPtr<IUnknown> unknown;
                if (FAILED(operation->GetActivateResult(&result, unknown.GetAddressOf())) || FAILED(result) || FAILED(unknown.As(&m_client))) return;

                WAVEFORMATEX format{};
                format.wFormatTag = WAVE_FORMAT_IEEE_FLOAT;
                format.nChannels = 2;
                format.nSamplesPerSec = sample_rate;
                format.wBitsPerSample = 32;
                format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
                format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
                if (FAILED(m_client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM, 200000, 0, &format, nullptr)) || FAILED(m_client->GetService(IID_PPV_ARGS(m_capture.GetAddressOf()))) || FAILED(m_client->Start()))
                {
                    close();
                    return;
                }
                m_process = process_id;
            }

            void close()
            {
                if (m_client) m_client->Stop();
                m_capture.Reset();
                m_client.Reset();
                m_process = 0;
                m_samples.fill(0.0f);
            }

            bool live() const { return m_capture != nullptr; }
            DWORD process() const { return m_process; }

            void read()
            {
                if (!m_capture) return;
                UINT32 packet = 0;
                while (SUCCEEDED(m_capture->GetNextPacketSize(&packet)) && packet > 0)
                {
                    BYTE *data = nullptr;
                    UINT32 frames = 0;
                    DWORD flags = 0;
                    if (FAILED(m_capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) break;
                    const float *samples = reinterpret_cast<const float *>(data);
                    for (UINT32 i = 0; i < frames; ++i)
                    {
                        m_samples[m_write] = (flags & AUDCLNT_BUFFERFLAGS_SILENT) ? 0.0f : (samples[i * 2] + samples[i * 2 + 1]) * 0.5f;
                        m_write = (m_write + 1) % fft_size;
                    }
                    m_capture->ReleaseBuffer(frames);
                }
            }

            template <std::size_t count>
            void bands(std::array<float, count> &out)
            {
                static std::array<float, fft_size> window = []() {
                    std::array<float, fft_size> w{};
                    for (int i = 0; i < fft_size; ++i) w[i] = 0.5f - 0.5f * std::cos(6.2831853f * i / (fft_size - 1));
                    return w;
                }();

                std::array<std::complex<float>, fft_size> bins;
                for (int i = 0; i < fft_size; ++i) bins[i] = m_samples[(m_write + i) % fft_size] * window[i];
                fft(bins);

                constexpr float low = 45.0f, high = 15000.0f;
                const float bin_hz = static_cast<float>(sample_rate) / fft_size;
                std::array<float, count> db{};
                float loudest = -120.0f;
                for (std::size_t band = 0; band < count; ++band)
                {
                    const float f0 = low * std::pow(high / low, static_cast<float>(band) / count);
                    const float f1 = low * std::pow(high / low, static_cast<float>(band + 1) / count);
                    const int b0 = (std::max)(1, static_cast<int>(f0 / bin_hz));
                    const int b1 = (std::max)(b0 + 1, static_cast<int>(f1 / bin_hz));
                    float energy = 0.0f;
                    for (int b = b0; b < b1 && b < fft_size / 2; ++b) energy = (std::max)(energy, std::abs(bins[b]));
                    const float magnitude = energy * 4.0f / fft_size;
                    db[band] = 20.0f * std::log10(magnitude + 1e-9f) + 4.5f * std::log2(std::sqrt(f0 * f1) / 1000.0f);
                    loudest = (std::max)(loudest, db[band]);
                }

                m_ceiling += (loudest - m_ceiling) * (loudest > m_ceiling ? 0.5f : 0.01f);
                m_ceiling = (std::max)(m_ceiling, -45.0f);
                constexpr float range = 42.0f;
                for (std::size_t band = 0; band < count; ++band) out[band] = std::clamp((db[band] - (m_ceiling - range)) / range, 0.0f, 1.0f);
            }

        private:
            static void fft(std::array<std::complex<float>, fft_size> &data)
            {
                for (int i = 1, j = 0; i < fft_size; ++i)
                {
                    int bit = fft_size >> 1;
                    for (; j & bit; bit >>= 1) j ^= bit;
                    j ^= bit;
                    if (i < j) std::swap(data[i], data[j]);
                }
                for (int length = 2; length <= fft_size; length <<= 1)
                {
                    const float angle = -6.2831853f / length;
                    const std::complex<float> step(std::cos(angle), std::sin(angle));
                    for (int i = 0; i < fft_size; i += length)
                    {
                        std::complex<float> w(1.0f, 0.0f);
                        for (int k = 0; k < length / 2; ++k)
                        {
                            const std::complex<float> u = data[i + k], v = data[i + k + length / 2] * w;
                            data[i + k] = u + v;
                            data[i + k + length / 2] = u - v;
                            w *= step;
                        }
                    }
                }
            }

            Microsoft::WRL::ComPtr<IAudioClient> m_client;
            Microsoft::WRL::ComPtr<IAudioCaptureClient> m_capture;
            DWORD m_process = 0;
            std::array<float, fft_size> m_samples{};
            int m_write = 0;
            float m_ceiling = -30.0f;
    };

    spotify::track_t fetch_track(const spotify::track_t *previous = nullptr)
    {
        using namespace winrt::Windows::Media::Control;
        using namespace winrt::Windows::Storage::Streams;

        spotify::track_t info;
        try
        {
            GlobalSystemMediaTransportControlsSession session = resolve_media_session();
            if (!session) return info;

            const auto properties = session.TryGetMediaPropertiesAsync().get();
            const auto playback = session.GetPlaybackInfo();
            const auto timeline = session.GetTimelineProperties();

            info.source_app = to_utf8(session.SourceAppUserModelId());
            info.title = to_utf8(properties.Title());
            info.artist = to_utf8(properties.Artist());
            info.album = to_utf8(properties.AlbumTitle());
            info.position_seconds = timeline.Position().count() / 10000000.0;
            info.duration_seconds = timeline.EndTime().count() / 10000000.0;
            info.playing = playback.PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;

            const bool track_matches_previous = previous != nullptr && previous->valid && info.source_app == previous->source_app && info.title == previous->title && info.artist == previous->artist && info.album == previous->album;

            if (track_matches_previous && !previous->thumbnail.empty())
            {
                info.thumbnail = previous->thumbnail;
            }
            else
            {
                const auto thumbnail = properties.Thumbnail();
                if (thumbnail)
                {
                    const auto stream = thumbnail.OpenReadAsync().get();
                    const auto size = static_cast<std::uint32_t>((std::min)(stream.Size(), static_cast<std::uint64_t>(16 * 1024 * 1024)));
                    if (size > 0)
                    {
                        DataReader reader(stream);
                        reader.LoadAsync(size).get();
                        info.thumbnail.resize(size);
                        reader.ReadBytes(info.thumbnail);
                        reader.DetachStream();
                    }
                }
            }

            info.valid = !info.title.empty() || !info.source_app.empty();
        }
        catch (...)
        {
        }
        return info;
    }
}

namespace
{
    void send_command(int command)
    {
        try
        {
            const auto session = resolve_media_session();
            if (!session) return;
            if (command == 1) session.TrySkipPreviousAsync().get();
            if (command == 2) session.TryTogglePlayPauseAsync().get();
            if (command == 3) session.TrySkipNextAsync().get();
        }
        catch (...)
        {
        }
    }
}

namespace spotify
{
    struct c_watcher::impl
    {
            mutable std::mutex mutex;
            std::condition_variable wake;
            std::thread worker;
            std::atomic<bool> running = false;
            std::atomic<bool> refresh_requested = false;
            std::chrono::milliseconds interval{400};
            track_t current;
            std::atomic<int> command = 0;
            std::array<float, level_count> levels{};
            std::array<float, level_count> spectrum{};
            std::atomic<bool> spectrum_live = false;
    };

    c_watcher::c_watcher() : m_impl(std::make_unique<impl>())
    {
    }

    c_watcher::~c_watcher()
    {
        stop();
    }

    void c_watcher::start(float interval_seconds)
    {
        if (m_impl->running.exchange(true)) return;
        m_impl->interval = std::chrono::milliseconds(static_cast<int>(std::clamp(interval_seconds, 0.1f, 5.0f) * 1000.0f));
        m_impl->worker = std::thread(
            [this]()
            {
                winrt::init_apartment(winrt::apartment_type::multi_threaded);
                session_meters meters;
                spectrum_capture capture;
                std::array<float, level_count> bands{};
                auto next_spectrum = std::chrono::steady_clock::now();
                std::string source_app;
                bool playing = false;
                float envelope = 0.0f;
                float sample_peak = 0.0f;
                float adaptive_ceiling = 0.04f;
                std::array<float, level_count> levels{};
                auto next_metadata = std::chrono::steady_clock::now();
                auto next_meter_resolve = next_metadata;
                auto next_history_sample = next_metadata;
                while (m_impl->running)
                {
                    const auto now = std::chrono::steady_clock::now();
                    if (m_impl->refresh_requested.exchange(false) || now >= next_metadata)
                    {
                        if (const int command = m_impl->command.exchange(0)) send_command(command);
                        track_t previous_info;
                        {
                            std::lock_guard lock(m_impl->mutex);
                            previous_info = m_impl->current;
                        }
                        track_t next = fetch_track(&previous_info);
                        const bool source_changed = next.source_app != source_app;
                        source_app = next.source_app;
                        playing = next.playing;
                        {
                            std::lock_guard lock(m_impl->mutex);
                            m_impl->current = std::move(next);
                        }
                        next_metadata = std::chrono::steady_clock::now() + m_impl->interval;
                        if (source_changed)
                        {
                            envelope = 0.0f;
                            sample_peak = 0.0f;
                            adaptive_ceiling = 0.04f;
                            levels.fill(0.0f);
                            next_meter_resolve = now;
                        }
                    }

                    if (now >= next_meter_resolve)
                    {
                        meters.resolve(source_app);
                        if (meters.process() != capture.process()) capture.open(meters.process());
                        m_impl->spectrum_live = capture.live();
                        next_meter_resolve = now + std::chrono::milliseconds(1500);
                    }

                    capture.read();
                    if (capture.live() && now >= next_spectrum)
                    {
                        if (playing) capture.bands(bands);
                        else bands.fill(0.0f);
                        {
                            std::lock_guard lock(m_impl->mutex);
                            m_impl->spectrum = bands;
                        }
                        next_spectrum = now + std::chrono::milliseconds(15);
                    }

                    float peak = playing ? meters.peak() : 0.0f;
                    if (peak < 0.0005f) peak = 0.0f;
                    const float ceiling_response = peak > adaptive_ceiling ? 0.28f : 0.015f;
                    adaptive_ceiling += (peak - adaptive_ceiling) * ceiling_response;
                    adaptive_ceiling = std::clamp(adaptive_ceiling, 0.008f, 1.0f);
                    const float normalized_peak = std::clamp(peak / adaptive_ceiling, 0.0f, 1.0f);
                    const float target = std::pow(normalized_peak, 0.65f) * 0.98f;
                    const float response = target > envelope ? 0.85f : 0.45f;
                    envelope += (target - envelope) * response;
                    sample_peak = (std::max)(sample_peak, envelope);
                    if (now >= next_history_sample)
                    {
                        for (std::size_t index = 0; index + 1 < levels.size(); ++index)
                        {
                            levels[index] = levels[index + 1];
                        }
                        levels.back() = std::clamp(sample_peak, 0.0f, 1.0f);
                        sample_peak = 0.0f;
                        {
                            std::lock_guard lock(m_impl->mutex);
                            m_impl->levels = levels;
                        }
                        next_history_sample = now + std::chrono::milliseconds(60);
                    }

                    std::unique_lock lock(m_impl->mutex);
                    m_impl->wake.wait_for(lock, std::chrono::milliseconds(8), [this]() { return !m_impl->running || m_impl->refresh_requested; });
                }
                capture.close();
                winrt::uninit_apartment();
            });
    }

    void c_watcher::stop()
    {
        if (!m_impl || !m_impl->running.exchange(false)) return;
        m_impl->wake.notify_all();
        if (m_impl->worker.joinable()) m_impl->worker.join();
    }

    void c_watcher::previous()
    {
        m_impl->command = 1;
        m_impl->refresh_requested = true;
        m_impl->wake.notify_all();
    }

    void c_watcher::toggle()
    {
        m_impl->command = 2;
        m_impl->refresh_requested = true;
        m_impl->wake.notify_all();
    }

    void c_watcher::next()
    {
        m_impl->command = 3;
        m_impl->refresh_requested = true;
        m_impl->wake.notify_all();
    }

    track_t c_watcher::snapshot() const
    {
        std::lock_guard lock(m_impl->mutex);
        return m_impl->current;
    }

    std::array<float, level_count> c_watcher::audio_levels() const
    {
        std::lock_guard lock(m_impl->mutex);
        return m_impl->levels;
    }
}

namespace spotify
{
    std::array<float, level_count> c_watcher::spectrum() const
    {
        std::lock_guard lock(m_impl->mutex);
        return m_impl->spectrum;
    }

    bool c_watcher::spectrum_live() const
    {
        return m_impl->spectrum_live;
    }
}
