/*
 * Minimal tinyalsa primary audio HAL for Acer One 8 T4-82L (MT6765 + MT6357)
 */

#define LOG_TAG "audio_hw_mt6761"

#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <cutils/str_parms.h>
#include <hardware/audio.h>
#include <hardware/hardware.h>
#include <log/log.h>
#include <tinyalsa/asoundlib.h>

#define AUDIO_CARD 0
#define PCM_PLAYBACK_DEV 0
#define PCM_CAPTURE_DEV 1
#define DEFAULT_RATE 48000
#define DEFAULT_CHANNELS 2
#define PERIOD_SIZE 480
#define PERIOD_COUNT 4

struct mt6761_audio_device {
    struct audio_hw_device hw_device;
    pthread_mutex_t lock;
    struct mixer *mixer;
    bool mic_mute;
};

struct mt6761_stream_out {
    struct audio_stream_out stream;
    struct mt6761_audio_device *dev;
    pthread_mutex_t lock;
    struct pcm *pcm;
    struct pcm_config config;
    bool standby;
    uint64_t written;
};

struct mt6761_stream_in {
    struct audio_stream_in stream;
    struct mt6761_audio_device *dev;
    pthread_mutex_t lock;
    struct pcm *pcm;
    struct pcm_config config;
    bool standby;
    uint64_t read_frames;
};

static void mixer_set_enum(struct mixer *m, const char *name, const char *val)
{
    struct mixer_ctl *ctl = m ? mixer_get_ctl_by_name(m, name) : NULL;
    if (ctl)
        mixer_ctl_set_enum_by_string(ctl, val);
}

static void mixer_set_all_max(struct mixer *m, const char *name)
{
    struct mixer_ctl *ctl = m ? mixer_get_ctl_by_name(m, name) : NULL;
    if (!ctl)
        return;
    int max = mixer_ctl_get_range_max(ctl);
    unsigned int n = mixer_ctl_get_num_values(ctl);
    for (unsigned int i = 0; i < n; i++)
        mixer_ctl_set_value(ctl, i, max);
}

static void route_playback(struct mt6761_audio_device *adev)
{
    if (!adev->mixer)
        adev->mixer = mixer_open(AUDIO_CARD);
    if (!adev->mixer)
        return;
    mixer_set_enum(adev->mixer, "DAC Select", "Normal Path");
    mixer_set_enum(adev->mixer, "Line out source", "Playback");
    mixer_set_enum(adev->mixer, "Headphone Left source", "DAC");
    mixer_set_enum(adev->mixer, "Headphone Right source", "DAC");
    mixer_set_all_max(adev->mixer, "Lineout Volume");
    mixer_set_all_max(adev->mixer, "Headphone Volume");
}

static void route_capture(struct mt6761_audio_device *adev)
{
    if (!adev->mixer)
        adev->mixer = mixer_open(AUDIO_CARD);
    if (!adev->mixer)
        return;
    mixer_set_enum(adev->mixer, "Mic Type Select", "DCC");
    mixer_set_enum(adev->mixer, "PGA L Select", "AIN0");
    mixer_set_enum(adev->mixer, "PGA R Select", "AIN0");
    mixer_set_all_max(adev->mixer, "Mic Volume");
}

static uint32_t out_get_sample_rate(const struct audio_stream *stream)
{
    return ((const struct mt6761_stream_out *)stream)->config.rate;
}

static int out_set_sample_rate(struct audio_stream *stream, uint32_t rate)
{
    return 0;
}

static size_t out_get_buffer_size(const struct audio_stream *stream)
{
    const struct mt6761_stream_out *out = (const struct mt6761_stream_out *)stream;
    return out->config.period_size * out->config.channels * sizeof(int16_t);
}

static audio_channel_mask_t out_get_channels(const struct audio_stream *stream)
{
    return AUDIO_CHANNEL_OUT_STEREO;
}

static audio_format_t out_get_format(const struct audio_stream *stream)
{
    return AUDIO_FORMAT_PCM_16_BIT;
}

static int out_set_format(struct audio_stream *stream, audio_format_t format)
{
    return 0;
}

static int out_standby(struct audio_stream *stream)
{
    struct mt6761_stream_out *out = (struct mt6761_stream_out *)stream;
    pthread_mutex_lock(&out->lock);
    if (!out->standby && out->pcm) {
        pcm_close(out->pcm);
        out->pcm = NULL;
    }
    out->standby = true;
    pthread_mutex_unlock(&out->lock);
    return 0;
}

static int out_dump(const struct audio_stream *stream, int fd)
{
    return 0;
}

static int out_set_parameters(struct audio_stream *stream, const char *kvpairs)
{
    return 0;
}

static char *out_get_parameters(const struct audio_stream *stream, const char *keys)
{
    return strdup("");
}

static uint32_t out_get_latency(const struct audio_stream_out *stream)
{
    const struct mt6761_stream_out *out = (const struct mt6761_stream_out *)stream;
    return (out->config.period_size * out->config.period_count * 1000) / out->config.rate;
}

static int out_set_volume(struct audio_stream_out *stream, float left, float right)
{
    return -ENOSYS;
}

static ssize_t out_write(struct audio_stream_out *stream, const void *buffer, size_t bytes)
{
    struct mt6761_stream_out *out = (struct mt6761_stream_out *)stream;
    size_t frame_size = out->config.channels * sizeof(int16_t);
    int ret = 0;

    pthread_mutex_lock(&out->lock);
    if (out->standby) {
        pthread_mutex_lock(&out->dev->lock);
        route_playback(out->dev);
        pthread_mutex_unlock(&out->dev->lock);

        out->pcm = pcm_open(AUDIO_CARD, PCM_PLAYBACK_DEV, PCM_OUT, &out->config);
        if (!out->pcm || !pcm_is_ready(out->pcm)) {
            ALOGE("pcm_open(out) failed: %s", out->pcm ? pcm_get_error(out->pcm) : "null");
            if (out->pcm) {
                pcm_close(out->pcm);
                out->pcm = NULL;
            }
            pthread_mutex_unlock(&out->lock);
            usleep((useconds_t)((bytes * 1000000ULL) / (out->config.rate * frame_size)));
            return bytes;
        }
        out->standby = false;
    }

    ret = pcm_write(out->pcm, buffer, bytes);
    if (ret == 0)
        out->written += bytes / frame_size;
    pthread_mutex_unlock(&out->lock);

    if (ret != 0)
        usleep((useconds_t)((bytes * 1000000ULL) / (out->config.rate * frame_size)));
    return bytes;
}

static int out_get_render_position(const struct audio_stream_out *stream, uint32_t *dsp_frames)
{
    const struct mt6761_stream_out *out = (const struct mt6761_stream_out *)stream;
    if (dsp_frames)
        *dsp_frames = (uint32_t)out->written;
    return 0;
}

static int out_add_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    return 0;
}

static int out_remove_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    return 0;
}

static int out_get_next_write_timestamp(const struct audio_stream_out *stream, int64_t *timestamp)
{
    return -ENOSYS;
}

static int out_get_presentation_position(const struct audio_stream_out *stream,
                                         uint64_t *frames, struct timespec *timestamp)
{
    const struct mt6761_stream_out *out = (const struct mt6761_stream_out *)stream;
    if (frames)
        *frames = out->written;
    if (timestamp)
        clock_gettime(CLOCK_MONOTONIC, timestamp);
    return 0;
}

static uint32_t in_get_sample_rate(const struct audio_stream *stream)
{
    return ((const struct mt6761_stream_in *)stream)->config.rate;
}

static int in_set_sample_rate(struct audio_stream *stream, uint32_t rate)
{
    return 0;
}

static size_t in_get_buffer_size(const struct audio_stream *stream)
{
    const struct mt6761_stream_in *in = (const struct mt6761_stream_in *)stream;
    return in->config.period_size * in->config.channels * sizeof(int16_t);
}

static audio_channel_mask_t in_get_channels(const struct audio_stream *stream)
{
    return AUDIO_CHANNEL_IN_STEREO;
}

static audio_format_t in_get_format(const struct audio_stream *stream)
{
    return AUDIO_FORMAT_PCM_16_BIT;
}

static int in_set_format(struct audio_stream *stream, audio_format_t format)
{
    return 0;
}

static int in_standby(struct audio_stream *stream)
{
    struct mt6761_stream_in *in = (struct mt6761_stream_in *)stream;
    pthread_mutex_lock(&in->lock);
    if (!in->standby && in->pcm) {
        pcm_close(in->pcm);
        in->pcm = NULL;
    }
    in->standby = true;
    pthread_mutex_unlock(&in->lock);
    return 0;
}

static int in_dump(const struct audio_stream *stream, int fd)
{
    return 0;
}

static int in_set_parameters(struct audio_stream *stream, const char *kvpairs)
{
    return 0;
}

static char *in_get_parameters(const struct audio_stream *stream, const char *keys)
{
    return strdup("");
}

static int in_set_gain(struct audio_stream_in *stream, float gain)
{
    return 0;
}

static ssize_t in_read(struct audio_stream_in *stream, void *buffer, size_t bytes)
{
    struct mt6761_stream_in *in = (struct mt6761_stream_in *)stream;
    size_t frame_size = in->config.channels * sizeof(int16_t);
    int ret = 0;

    pthread_mutex_lock(&in->lock);
    if (in->standby) {
        pthread_mutex_lock(&in->dev->lock);
        route_capture(in->dev);
        pthread_mutex_unlock(&in->dev->lock);

        in->pcm = pcm_open(AUDIO_CARD, PCM_CAPTURE_DEV, PCM_IN, &in->config);
        if (!in->pcm || !pcm_is_ready(in->pcm)) {
            ALOGE("pcm_open(in) failed: %s", in->pcm ? pcm_get_error(in->pcm) : "null");
            if (in->pcm) {
                pcm_close(in->pcm);
                in->pcm = NULL;
            }
            pthread_mutex_unlock(&in->lock);
            memset(buffer, 0, bytes);
            usleep((useconds_t)((bytes * 1000000ULL) / (in->config.rate * frame_size)));
            return bytes;
        }
        in->standby = false;
    }

    ret = pcm_read(in->pcm, buffer, bytes);
    if (ret == 0)
        in->read_frames += bytes / frame_size;
    else
        memset(buffer, 0, bytes);
    pthread_mutex_unlock(&in->lock);

    if (in->dev->mic_mute)
        memset(buffer, 0, bytes);
    return bytes;
}

static uint32_t in_get_input_frames_lost(struct audio_stream_in *stream)
{
    return 0;
}

static int in_add_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    return 0;
}

static int in_remove_audio_effect(const struct audio_stream *stream, effect_handle_t effect)
{
    return 0;
}

static int adev_open_output_stream(struct audio_hw_device *dev, audio_io_handle_t handle,
                                   audio_devices_t devices, audio_output_flags_t flags,
                                   struct audio_config *config,
                                   struct audio_stream_out **stream_out, const char *address)
{
    struct mt6761_audio_device *adev = (struct mt6761_audio_device *)dev;
    struct mt6761_stream_out *out = calloc(1, sizeof(*out));
    if (!out)
        return -ENOMEM;

    pthread_mutex_init(&out->lock, NULL);
    out->dev = adev;
    out->standby = true;
    out->config.channels = DEFAULT_CHANNELS;
    out->config.rate = DEFAULT_RATE;
    out->config.period_size = PERIOD_SIZE;
    out->config.period_count = PERIOD_COUNT;
    out->config.format = PCM_FORMAT_S16_LE;

    out->stream.common.get_sample_rate = out_get_sample_rate;
    out->stream.common.set_sample_rate = out_set_sample_rate;
    out->stream.common.get_buffer_size = out_get_buffer_size;
    out->stream.common.get_channels = out_get_channels;
    out->stream.common.get_format = out_get_format;
    out->stream.common.set_format = out_set_format;
    out->stream.common.standby = out_standby;
    out->stream.common.dump = out_dump;
    out->stream.common.set_parameters = out_set_parameters;
    out->stream.common.get_parameters = out_get_parameters;
    out->stream.common.add_audio_effect = out_add_audio_effect;
    out->stream.common.remove_audio_effect = out_remove_audio_effect;
    out->stream.get_latency = out_get_latency;
    out->stream.set_volume = out_set_volume;
    out->stream.write = out_write;
    out->stream.get_render_position = out_get_render_position;
    out->stream.get_next_write_timestamp = out_get_next_write_timestamp;
    out->stream.get_presentation_position = out_get_presentation_position;

    if (config) {
        config->sample_rate = out->config.rate;
        config->channel_mask = AUDIO_CHANNEL_OUT_STEREO;
        config->format = AUDIO_FORMAT_PCM_16_BIT;
    }

    *stream_out = &out->stream;
    return 0;
}

static void adev_close_output_stream(struct audio_hw_device *dev, struct audio_stream_out *stream)
{
    out_standby(&stream->common);
    free(stream);
}

static int adev_set_parameters(struct audio_hw_device *dev, const char *kvpairs)
{
    return 0;
}

static char *adev_get_parameters(const struct audio_hw_device *dev, const char *keys)
{
    return strdup("");
}

static int adev_init_check(const struct audio_hw_device *dev)
{
    return 0;
}

static int adev_set_voice_volume(struct audio_hw_device *dev, float volume)
{
    return 0;
}

static int adev_set_master_volume(struct audio_hw_device *dev, float volume)
{
    return -ENOSYS;
}

static int adev_get_master_volume(struct audio_hw_device *dev, float *volume)
{
    return -ENOSYS;
}

static int adev_set_mode(struct audio_hw_device *dev, audio_mode_t mode)
{
    return 0;
}

static int adev_set_mic_mute(struct audio_hw_device *dev, bool state)
{
    struct mt6761_audio_device *adev = (struct mt6761_audio_device *)dev;
    adev->mic_mute = state;
    return 0;
}

static int adev_get_mic_mute(const struct audio_hw_device *dev, bool *state)
{
    const struct mt6761_audio_device *adev = (const struct mt6761_audio_device *)dev;
    if (state)
        *state = adev->mic_mute;
    return 0;
}

static size_t adev_get_input_buffer_size(const struct audio_hw_device *dev,
                                         const struct audio_config *config)
{
    return PERIOD_SIZE * DEFAULT_CHANNELS * sizeof(int16_t);
}

static int adev_open_input_stream(struct audio_hw_device *dev, audio_io_handle_t handle,
                                  audio_devices_t devices, struct audio_config *config,
                                  struct audio_stream_in **stream_in, audio_input_flags_t flags,
                                  const char *address, audio_source_t source)
{
    struct mt6761_audio_device *adev = (struct mt6761_audio_device *)dev;
    struct mt6761_stream_in *in = calloc(1, sizeof(*in));
    if (!in)
        return -ENOMEM;

    pthread_mutex_init(&in->lock, NULL);
    in->dev = adev;
    in->standby = true;
    in->config.channels = DEFAULT_CHANNELS;
    in->config.rate = DEFAULT_RATE;
    in->config.period_size = PERIOD_SIZE;
    in->config.period_count = PERIOD_COUNT;
    in->config.format = PCM_FORMAT_S16_LE;

    in->stream.common.get_sample_rate = in_get_sample_rate;
    in->stream.common.set_sample_rate = in_set_sample_rate;
    in->stream.common.get_buffer_size = in_get_buffer_size;
    in->stream.common.get_channels = in_get_channels;
    in->stream.common.get_format = in_get_format;
    in->stream.common.set_format = in_set_format;
    in->stream.common.standby = in_standby;
    in->stream.common.dump = in_dump;
    in->stream.common.set_parameters = in_set_parameters;
    in->stream.common.get_parameters = in_get_parameters;
    in->stream.common.add_audio_effect = in_add_audio_effect;
    in->stream.common.remove_audio_effect = in_remove_audio_effect;
    in->stream.set_gain = in_set_gain;
    in->stream.read = in_read;
    in->stream.get_input_frames_lost = in_get_input_frames_lost;

    if (config) {
        config->sample_rate = in->config.rate;
        config->channel_mask = AUDIO_CHANNEL_IN_STEREO;
        config->format = AUDIO_FORMAT_PCM_16_BIT;
    }

    *stream_in = &in->stream;
    return 0;
}

static void adev_close_input_stream(struct audio_hw_device *dev, struct audio_stream_in *stream)
{
    in_standby(&stream->common);
    free(stream);
}

static int adev_dump(const audio_hw_device_t *device, int fd)
{
    return 0;
}

static int adev_close(hw_device_t *device)
{
    struct mt6761_audio_device *adev = (struct mt6761_audio_device *)device;
    if (adev->mixer)
        mixer_close(adev->mixer);
    free(adev);
    return 0;
}

static int adev_open(const hw_module_t *module, const char *name, hw_device_t **device)
{
    if (strcmp(name, AUDIO_HARDWARE_INTERFACE) != 0)
        return -EINVAL;

    struct mt6761_audio_device *adev = calloc(1, sizeof(*adev));
    if (!adev)
        return -ENOMEM;

    pthread_mutex_init(&adev->lock, NULL);
    adev->hw_device.common.tag = HARDWARE_DEVICE_TAG;
    adev->hw_device.common.version = AUDIO_DEVICE_API_VERSION_2_0;
    adev->hw_device.common.module = (struct hw_module_t *)module;
    adev->hw_device.common.close = adev_close;

    adev->hw_device.init_check = adev_init_check;
    adev->hw_device.set_voice_volume = adev_set_voice_volume;
    adev->hw_device.set_master_volume = adev_set_master_volume;
    adev->hw_device.get_master_volume = adev_get_master_volume;
    adev->hw_device.set_mode = adev_set_mode;
    adev->hw_device.set_mic_mute = adev_set_mic_mute;
    adev->hw_device.get_mic_mute = adev_get_mic_mute;
    adev->hw_device.set_parameters = adev_set_parameters;
    adev->hw_device.get_parameters = adev_get_parameters;
    adev->hw_device.get_input_buffer_size = adev_get_input_buffer_size;
    adev->hw_device.open_output_stream = adev_open_output_stream;
    adev->hw_device.close_output_stream = adev_close_output_stream;
    adev->hw_device.open_input_stream = adev_open_input_stream;
    adev->hw_device.close_input_stream = adev_close_input_stream;
    adev->hw_device.dump = adev_dump;

    *device = &adev->hw_device.common;
    return 0;
}

static struct hw_module_methods_t hal_module_methods = {
    .open = adev_open,
};

struct audio_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = AUDIO_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = AUDIO_HARDWARE_MODULE_ID,
        .name = "MT6761 TinyALSA Audio HAL",
        .author = "LineageOS T482L",
        .methods = &hal_module_methods,
    },
};
