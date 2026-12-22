#include "waylandclipboard.h"
#include "wlr-data-control-unstable-v1-client-protocol.h"

#include <QSocketNotifier>
#include <QTimer>
#include <QDebug>

#include <wayland-client.h>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

namespace {

const wl_registry_listener kRegistryListener = {
    nullptr, // filled in cpp
    nullptr
};

} // namespace

WaylandClipboard::WaylandClipboard(QObject *parent)
    : QObject(parent)
{
    m_display = wl_display_connect(nullptr);
    if (!m_display)
        return;

    static const wl_registry_listener registryListener = {
        &WaylandClipboard::onRegistryGlobal,
        &WaylandClipboard::onRegistryGlobalRemove
    };

    m_registry = wl_display_get_registry(m_display);
    wl_registry_add_listener(m_registry, &registryListener, this);
    wl_display_roundtrip(m_display);

    setupDataDevice();
    if (!m_device) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
        wl_display_disconnect(m_display);
        m_display = nullptr;
        return;
    }

    wl_display_roundtrip(m_display);

    const int fd = wl_display_get_fd(m_display);
    m_notifier = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &WaylandClipboard::dispatchEvents);
}

WaylandClipboard::~WaylandClipboard()
{
    if (m_notifier) {
        m_notifier->setEnabled(false);
    }
    if (m_activeSource) {
        zwlr_data_control_source_v1_destroy(m_activeSource);
        m_activeSource = nullptr;
    }
    if (m_device) {
        zwlr_data_control_device_v1_destroy(m_device);
        m_device = nullptr;
    }
    if (m_manager) {
        zwlr_data_control_manager_v1_destroy(m_manager);
        m_manager = nullptr;
    }
    if (m_seat) {
        wl_seat_destroy(m_seat);
        m_seat = nullptr;
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
    }
    if (m_display) {
        wl_display_disconnect(m_display);
        m_display = nullptr;
    }
}

bool WaylandClipboard::isAvailable() const
{
    return m_display != nullptr && m_manager != nullptr && m_device != nullptr;
}

void WaylandClipboard::setIgnorePredicate(std::function<bool()> pred)
{
    m_ignorePredicate = std::move(pred);
}

void WaylandClipboard::onRegistryGlobal(void *data, wl_registry *registry, uint32_t name,
                                        const char *interface, uint32_t version)
{
    auto *self = static_cast<WaylandClipboard *>(data);
    if (std::strcmp(interface, wl_seat_interface.name) == 0 && !self->m_seat) {
        self->m_seat = static_cast<wl_seat *>(
            wl_registry_bind(registry, name, &wl_seat_interface, 1));
    } else if (std::strcmp(interface, zwlr_data_control_manager_v1_interface.name) == 0 && !self->m_manager) {
        const uint32_t bindVer = version >= 2 ? 2 : 1;
        self->m_manager = static_cast<zwlr_data_control_manager_v1 *>(
            wl_registry_bind(registry, name, &zwlr_data_control_manager_v1_interface, bindVer));
    }
}

void WaylandClipboard::onRegistryGlobalRemove(void *, wl_registry *, uint32_t)
{
}

void WaylandClipboard::setupDataDevice()
{
    if (!m_manager || !m_seat || m_device)
        return;

    static const zwlr_data_control_device_v1_listener deviceListener = {
        &WaylandClipboard::onDataOffer,
        &WaylandClipboard::onSelection,
        &WaylandClipboard::onFinished,
        &WaylandClipboard::onPrimarySelection
    };

    m_device = zwlr_data_control_manager_v1_get_data_device(m_manager, m_seat);
    zwlr_data_control_device_v1_add_listener(m_device, &deviceListener, this);
}

void WaylandClipboard::dispatchEvents()
{
    if (!m_display)
        return;
    if (wl_display_dispatch(m_display) < 0) {
        if (m_notifier)
            m_notifier->setEnabled(false);
        return;
    }
    wl_display_flush(m_display);
}

void WaylandClipboard::onOfferMime(void *data, zwlr_data_control_offer_v1 *, const char *mime_type)
{
    auto *offerData = static_cast<OfferData *>(data);
    if (offerData && mime_type)
        offerData->mimeTypes.append(QString::fromUtf8(mime_type));
}

void WaylandClipboard::onDataOffer(void *, zwlr_data_control_device_v1 *,
                                   zwlr_data_control_offer_v1 *offer)
{
    static const zwlr_data_control_offer_v1_listener offerListener = {
        &WaylandClipboard::onOfferMime
    };
    auto *offerData = new OfferData();
    zwlr_data_control_offer_v1_add_listener(offer, &offerListener, offerData);
}

void WaylandClipboard::onSelection(void *data, zwlr_data_control_device_v1 *,
                                   zwlr_data_control_offer_v1 *offer)
{
    auto *self = static_cast<WaylandClipboard *>(data);
    if (!offer)
        return;

    auto *offerData = static_cast<OfferData *>(zwlr_data_control_offer_v1_get_user_data(offer));
    QStringList mimes;
    if (offerData) {
        mimes = offerData->mimeTypes;
        delete offerData;
        zwlr_data_control_offer_v1_set_user_data(offer, nullptr);
    }

    if (self->m_settingOwnSelection) {
        self->m_settingOwnSelection = false;
        zwlr_data_control_offer_v1_destroy(offer);
        return;
    }

    if (self->m_ignorePredicate && self->m_ignorePredicate()) {
        zwlr_data_control_offer_v1_destroy(offer);
        return;
    }

    static const QStringList kPreferredTextMimes = {
        QStringLiteral("text/plain;charset=utf-8"),
        QStringLiteral("UTF8_STRING"),
        QStringLiteral("text/plain"),
        QStringLiteral("STRING"),
        QStringLiteral("TEXT")
    };

    QString chosenMime;
    for (const QString &m : kPreferredTextMimes) {
        if (mimes.contains(m)) {
            chosenMime = m;
            break;
        }
    }

    if (!chosenMime.isEmpty()) {
        self->readOfferAsync(offer, chosenMime);
        return;
    }

    bool hasImage = false;
    for (const QString &m : mimes) {
        if (m.startsWith(QStringLiteral("image/"))) {
            hasImage = true;
            break;
        }
    }
    zwlr_data_control_offer_v1_destroy(offer);
    if (hasImage)
        emit self->imageCopied();
}

void WaylandClipboard::onPrimarySelection(void *, zwlr_data_control_device_v1 *,
                                          zwlr_data_control_offer_v1 *offer)
{
    if (!offer)
        return;
    auto *offerData = static_cast<OfferData *>(zwlr_data_control_offer_v1_get_user_data(offer));
    delete offerData;
    zwlr_data_control_offer_v1_set_user_data(offer, nullptr);
    zwlr_data_control_offer_v1_destroy(offer);
}

void WaylandClipboard::onFinished(void *data, zwlr_data_control_device_v1 *)
{
    auto *self = static_cast<WaylandClipboard *>(data);
    if (self->m_device) {
        zwlr_data_control_device_v1_destroy(self->m_device);
        self->m_device = nullptr;
    }
}

void WaylandClipboard::readOfferAsync(zwlr_data_control_offer_v1 *offer, const QString &mime)
{
    int pipefd[2];
    if (::pipe2(pipefd, O_CLOEXEC | O_NONBLOCK) != 0) {
        zwlr_data_control_offer_v1_destroy(offer);
        return;
    }

    const QByteArray mimeUtf8 = mime.toUtf8();
    zwlr_data_control_offer_v1_receive(offer, mimeUtf8.constData(), pipefd[1]);
    wl_display_flush(m_display);
    ::close(pipefd[1]);
    zwlr_data_control_offer_v1_destroy(offer);

    auto *buffer = new QByteArray();
    auto *readNotifier = new QSocketNotifier(pipefd[0], QSocketNotifier::Read, this);
    auto *timeout = new QTimer(this);
    timeout->setSingleShot(true);

    auto finish = [this, pipefd0 = pipefd[0], buffer, readNotifier, timeout](bool emitResult) {
        readNotifier->setEnabled(false);
        timeout->stop();
        ::close(pipefd0);
        if (emitResult && !buffer->isEmpty()) {
            const QString text = QString::fromUtf8(*buffer);
            if (!text.isEmpty())
                emit textCopied(text);
        }
        delete buffer;
        readNotifier->deleteLater();
        timeout->deleteLater();
    };

    connect(readNotifier, &QSocketNotifier::activated, this, [pipefd0 = pipefd[0], buffer, finish]() {
        char chunk[4096];
        for (;;) {
            const ssize_t n = ::read(pipefd0, chunk, sizeof(chunk));
            if (n > 0) {
                buffer->append(chunk, int(n));
                if (buffer->size() > 512 * 1024) {
                    finish(true);
                    return;
                }
            } else if (n == 0) {
                finish(true);
                return;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    return;
                finish(false);
                return;
            }
        }
    });

    connect(timeout, &QTimer::timeout, this, [finish]() {
        finish(true);
    });
    timeout->start(1000);
}

void WaylandClipboard::onSourceSend(void *data, zwlr_data_control_source_v1 *,
                                    const char *, int32_t fd)
{
    auto *self = static_cast<WaylandClipboard *>(data);
    const QByteArray payload = self->m_ownedUtf8;
    const char *ptr = payload.constData();
    ssize_t remaining = payload.size();
    while (remaining > 0) {
        const ssize_t written = ::write(fd, ptr, size_t(remaining));
        if (written < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        ptr += written;
        remaining -= written;
    }
    ::close(fd);
}

void WaylandClipboard::onSourceCancelled(void *data, zwlr_data_control_source_v1 *source)
{
    auto *self = static_cast<WaylandClipboard *>(data);
    if (self->m_activeSource == source)
        self->m_activeSource = nullptr;
    zwlr_data_control_source_v1_destroy(source);
}

bool WaylandClipboard::setText(const QString &text)
{
    if (!isAvailable())
        return false;

    static const zwlr_data_control_source_v1_listener sourceListener = {
        &WaylandClipboard::onSourceSend,
        &WaylandClipboard::onSourceCancelled
    };

    m_ownedUtf8 = text.toUtf8();
    zwlr_data_control_source_v1 *source = zwlr_data_control_manager_v1_create_data_source(m_manager);
    if (!source)
        return false;

    zwlr_data_control_source_v1_add_listener(source, &sourceListener, this);
    zwlr_data_control_source_v1_offer(source, "text/plain;charset=utf-8");
    zwlr_data_control_source_v1_offer(source, "text/plain");
    zwlr_data_control_source_v1_offer(source, "UTF8_STRING");
    zwlr_data_control_source_v1_offer(source, "STRING");
    zwlr_data_control_source_v1_offer(source, "TEXT");

    if (m_activeSource) {
        zwlr_data_control_source_v1_destroy(m_activeSource);
        m_activeSource = nullptr;
    }
    m_activeSource = source;
    m_settingOwnSelection = true;
    zwlr_data_control_device_v1_set_selection(m_device, source);
    wl_display_flush(m_display);
    return true;
}
