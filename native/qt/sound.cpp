#include "sound.h"
#ifdef CASANDRA_PULSE
#include <QAbstractEventDispatcher>
#include <array>
#include <cstring>
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>
extern "C" void casandra_analyze(const int16_t *, float *, bool);
namespace {
void release(pa_operation *op) {
    if (op)
        pa_operation_unref(op);
}
QString str(const char *p) {
    return p ? QString::fromUtf8(p).left(160) : QString();
}
} // namespace
struct Sound::Impl {
    Sound *q;
    // Qt's Linux GLib dispatcher drives the asynchronous Pulse protocol.
    // Starting corked lets us check both the monitor and its sink before PCM flows.
    pa_glib_mainloop *loop = pa_glib_mainloop_new(nullptr);
    pa_context *ctx = pa_context_new(pa_glib_mainloop_get_api(loop), "Casandra");
    pa_stream *stream = nullptr;
    QTimer debounce;
    QString output, input, monitor;
    uint32_t source = PA_INVALID_INDEX;
    struct Node {
        QString kind, name, label;
        uint32_t id, sink;
        bool mute;
        pa_cvolume vol;
    };
    QMap<QString, Node> nodes;
    bool waiting = false, dirty = false;
    int pending = 0;
    std::array<int16_t, 512> buffer{};
    size_t used = 0;
    explicit Impl(Sound *parent) : q(parent) {
        debounce.setSingleShot(true);
        QObject::connect(&debounce, &QTimer::timeout, q, [this] { refresh(); });
        pa_context_set_state_callback(
            ctx,
            [](pa_context *c, void *data) {
                auto self = static_cast<Impl *>(data);
                auto state = pa_context_get_state(c);
                if (state == PA_CONTEXT_READY) {
                    pa_context_set_subscribe_callback(
                        c,
                        [](pa_context *, pa_subscription_event_type_t event, uint32_t, void *d) {
                            auto s = static_cast<Impl *>(d);
                            const auto type = event & PA_SUBSCRIPTION_EVENT_FACILITY_MASK;
                            if (type == PA_SUBSCRIPTION_EVENT_SERVER ||
                                ((event & PA_SUBSCRIPTION_EVENT_TYPE_MASK) ==
                                     PA_SUBSCRIPTION_EVENT_REMOVE &&
                                 (type == PA_SUBSCRIPTION_EVENT_SOURCE ||
                                  type == PA_SUBSCRIPTION_EVENT_SINK)))
                                s->endCapture();
                            if (!s->debounce.isActive())
                                s->debounce.start(70);
                        },
                        self);
                    release(pa_context_subscribe(c,
                                                 pa_subscription_mask_t(PA_SUBSCRIPTION_MASK_SERVER |
                                                                        PA_SUBSCRIPTION_MASK_SINK |
                                                                        PA_SUBSCRIPTION_MASK_SOURCE |
                                                                        PA_SUBSCRIPTION_MASK_SINK_INPUT),
                                                 nullptr, nullptr));
                    self->refresh();
                } else if (!PA_CONTEXT_IS_GOOD(state)) {
                    self->endCapture();
                    self->nodes.clear();
                    self->status("Audio unavailable. Reopen to reconnect.");
                }
            },
            this);
        if (pa_context_connect(ctx, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) < 0)
            status("Audio server unavailable.");
    }
    ~Impl() {
        endCapture();
        pa_context_set_state_callback(ctx, nullptr, nullptr);
        pa_context_set_subscribe_callback(ctx, nullptr, nullptr);
        pa_context_disconnect(ctx);
        pa_context_unref(ctx);
        pa_glib_mainloop_free(loop);
    }
    void status(QString msg) {
        q->message = msg;
        emit q->changed();
    }
    void endCapture() {
        if (stream) {
            pa_stream_set_read_callback(stream, nullptr, nullptr);
            pa_stream_set_state_callback(stream, nullptr, nullptr);
            pa_stream_disconnect(stream);
            pa_stream_unref(stream);
            stream = nullptr;
        }
        used = 0;
        buffer.fill(0);
        q->samples.clear();
        emit q->frame();
    }
    void capture() {
        if (q->mode == "off" || stream)
            return;
        if (source == PA_INVALID_INDEX || monitor.isEmpty()) {
            status("No verified output monitor.");
            return;
        }
        pa_sample_spec spec{PA_SAMPLE_S16NE, 16000, 1};
        stream = pa_stream_new(ctx, "Casandra · Output visualizer", &spec, nullptr);
        if (!stream) {
            status("Visualizer unavailable.");
            return;
        }
        pa_stream_set_state_callback(
            stream,
            [](pa_stream *s, void *data) {
                auto self = static_cast<Impl *>(data);
                auto state = pa_stream_get_state(s);
                if (state == PA_STREAM_READY) {
                    if (pa_stream_get_device_index(s) != self->source ||
                        str(pa_stream_get_device_name(s)) != self->monitor) {
                        self->endCapture();
                        self->status("Output changed. Capture stopped.");
                        return;
                    }
                    release(pa_stream_cork(s, 0, nullptr, nullptr));
                    self->status("Visualizing output · " + self->output);
                } else if (!PA_STREAM_IS_GOOD(state)) {
                    self->endCapture();
                    self->status("Output monitor unavailable.");
                }
            },
            this);
        pa_stream_set_read_callback(
            stream,
            [](pa_stream *s, size_t, void *data) {
                auto self = static_cast<Impl *>(data);
                const void *p = nullptr;
                size_t size = 0;
                if (pa_stream_peek(s, &p, &size) < 0 || !size)
                    return;
                if (p && pa_stream_get_device_index(s) == self->source)
                    self->feed(static_cast<const int16_t *>(p), size / 2);
                pa_stream_drop(s);
            },
            this);
        pa_buffer_attr attr{8192, UINT32_MAX, UINT32_MAX, UINT32_MAX, 1024};
        if (pa_stream_connect_record(stream, monitor.toUtf8().constData(), &attr,
                                     pa_stream_flags_t(PA_STREAM_DONT_MOVE | PA_STREAM_START_CORKED |
                                                       PA_STREAM_ADJUST_LATENCY)) < 0) {
            endCapture();
            status("Cannot open output monitor.");
        }
    }
    void feed(const int16_t *data, size_t size) {
        while (size) {
            const auto count = std::min(size, buffer.size() - used);
            std::copy_n(data, count, buffer.data() + used);
            data += count;
            size -= count;
            used += count;
            if (used != buffer.size())
                continue;
            used = 0;
            float bands[48];
            casandra_analyze(buffer.data(), bands, q->mode == "wave");
            q->samples.clear();
            for (auto x : bands)
                q->samples << x;
            emit q->frame();
        }
    }
    QMap<QString, Node> next;
    QMap<QString, QPair<uint32_t, QString>> monitors;
    QMap<uint32_t, uint32_t> verified;
    // Publish only after the four lists belong to the same refresh.
    void done() {
        if (--pending)
            return;
        nodes = next;
        auto pair = monitors.value(output, {PA_INVALID_INDEX, {}});
        for (const auto &node : nodes)
            if (node.kind == "sink" && node.name == output &&
                verified.value(pair.first, PA_INVALID_INDEX) != node.id)
                pair = {PA_INVALID_INDEX, {}};
        if (pair.first != source || pair.second != monitor)
            endCapture();
        source = pair.first;
        monitor = pair.second;
        capture();
        emit q->changed();
        if (dirty) {
            dirty = false;
            debounce.start(70);
        }
    }
    void refresh() {
        if (pending) {
            dirty = true;
            return;
        }
        if (pa_context_get_state(ctx) != PA_CONTEXT_READY)
            return;
        pending = 4;
        next.clear();
        monitors.clear();
        verified.clear();
        output.clear();
        input.clear();
        auto watch = [this](auto op) {
            if (op)
                release(op);
            else
                done();
        };
        watch(pa_context_get_server_info(
            ctx,
            [](auto *, const pa_server_info *i, void *d) {
                auto self = static_cast<Impl *>(d);
                if (i) {
                    self->output = str(i->default_sink_name);
                    self->input = str(i->default_source_name);
                }
                self->done();
            },
            this));
        watch(pa_context_get_sink_info_list(
            ctx,
            [](auto *, const pa_sink_info *i, int end, void *d) {
                auto self = static_cast<Impl *>(d);
                if (end) {
                    self->done();
                    return;
                }
                self->monitors[str(i->name)] = {i->monitor_source, str(i->monitor_source_name)};
                self->next["sink" + QString::number(i->index)] = {
                    "sink", str(i->name), str(i->description), i->index, 0, bool(i->mute), i->volume};
            },
            this));
        watch(pa_context_get_source_info_list(
            ctx,
            [](auto *, const pa_source_info *i, int end, void *d) {
                auto self = static_cast<Impl *>(d);
                if (end) {
                    self->done();
                    return;
                }
                if (i->monitor_of_sink != PA_INVALID_INDEX) {
                    self->verified[i->index] = i->monitor_of_sink;
                    return;
                }
                self->next["source" + QString::number(i->index)] = {
                    "source", str(i->name), str(i->description), i->index, 0, bool(i->mute), i->volume};
            },
            this));
        watch(pa_context_get_sink_input_info_list(
            ctx,
            [](auto *, const pa_sink_input_info *i, int end, void *d) {
                auto self = static_cast<Impl *>(d);
                if (end) {
                    self->done();
                    return;
                }
                auto label = str(pa_proplist_gets(i->proplist, PA_PROP_APPLICATION_NAME));
                if (self->next.size() < 256)
                    self->next["stream" + QString::number(i->index)] = {
                        "stream",      {},       label.isEmpty() ? str(i->name) : label, i->index, i->sink,
                        bool(i->mute), i->volume};
            },
            this));
    }
    void apply(QString key, QString action, int value) {
        if (!q->mixer || waiting || !nodes.contains(key) || pa_context_get_state(ctx) != PA_CONTEXT_READY)
            return;
        const auto n = nodes[key];
        const bool out = n.kind == "sink", in = n.kind == "source";
        pa_operation *op = nullptr;
        auto cb = [](pa_context *, int ok, void *data) {
            auto self = static_cast<Impl *>(data);
            self->waiting = false;
            self->status(ok ? "" : "Audio request rejected.");
            self->refresh();
        };
        if (action == "volume" && value >= 0 && value <= 100 && n.vol.channels) {
            pa_cvolume v = n.vol;
            pa_cvolume_scale(&v, PA_VOLUME_NORM * value / 100);
            op = out  ? pa_context_set_sink_volume_by_index(ctx, n.id, &v, cb, this)
                 : in ? pa_context_set_source_volume_by_index(ctx, n.id, &v, cb, this)
                      : pa_context_set_sink_input_volume(ctx, n.id, &v, cb, this);
        } else if (action == "mute")
            op = out  ? pa_context_set_sink_mute_by_index(ctx, n.id, !n.mute, cb, this)
                 : in ? pa_context_set_source_mute_by_index(ctx, n.id, !n.mute, cb, this)
                      : pa_context_set_sink_input_mute(ctx, n.id, !n.mute, cb, this);
        else if (action == "default" && (out || in))
            op = out ? pa_context_set_default_sink(ctx, n.name.toUtf8(), cb, this)
                     : pa_context_set_default_source(ctx, n.name.toUtf8(), cb, this);
        else if (n.kind == "stream" && nodes.contains(action) && nodes[action].kind == "sink")
            op = pa_context_move_sink_input_by_index(ctx, n.id, nodes[action].id, cb, this);
        waiting = op;
        release(op);
        status(waiting ? "Waiting for audio server…" : "Audio operation unavailable.");
    }
};
#else
struct Sound::Impl {};
#endif
Sound::Sound() = default;
Sound::~Sound() {
    engine.reset();
}
void Sound::configure(bool visible, QString style) {
    if (mixer == visible && mode == style)
        return;
    engine.reset();
    mixer = visible;
    mode = style;
    samples.clear();
    message.clear();
    if (mixer || style != "off") {
#ifdef CASANDRA_PULSE
        engine = std::make_unique<Impl>(this);
#else
        message = "Built without PulseAudio client support. Use Plasma audio controls.";
#endif
    }
    emit changed();
    emit frame();
}
void Sound::apply(QString id, QString operation, int value) {
#ifdef CASANDRA_PULSE
    if (engine)
        engine->apply(id, operation, value);
#endif
}
QVariantList Sound::rows() const {
    QVariantList list;
#ifdef CASANDRA_PULSE
    if (engine && mixer) {
        for (auto it = engine->nodes.cbegin(); it != engine->nodes.cend(); ++it) {
            const auto &n = it.value();
            list << QVariantMap{
                {"key", it.key()},
                {"label", n.label},
                {"kind", n.kind},
                {"mute", n.mute},
                {"sink", n.sink},
                {"index", n.id},
                {"default",
                 !n.name.isEmpty() && (n.kind == "sink" ? engine->output : engine->input) == n.name},
                {"volume", qRound(pa_cvolume_avg(&n.vol) * 100. / PA_VOLUME_NORM)}};
        }
    }
#endif
    return list;
}
