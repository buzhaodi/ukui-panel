#ifndef WAYLANDCLIPBOARD_H
#define WAYLANDCLIPBOARD_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <functional>

struct wl_display;
struct wl_registry;
struct wl_seat;
struct zwlr_data_control_manager_v1;
struct zwlr_data_control_device_v1;
struct zwlr_data_control_source_v1;
struct zwlr_data_control_offer_v1;
class QSocketNotifier;

class WaylandClipboard : public QObject
{
    Q_OBJECT
public:
    explicit WaylandClipboard(QObject *parent = nullptr);
    ~WaylandClipboard() override;

    bool isAvailable() const;
    bool setText(const QString &text);
    void setIgnorePredicate(std::function<bool()> pred);

Q_SIGNALS:
    void textCopied(const QString &text);
    void imageCopied();

private:
    struct OfferData {
        QStringList mimeTypes;
    };

    void setupDataDevice();
    void dispatchEvents();
    void readOfferAsync(zwlr_data_control_offer_v1 *offer, const QString &mime);

    static void onRegistryGlobal(void *data, wl_registry *registry, uint32_t name,
                                 const char *interface, uint32_t version);
    static void onRegistryGlobalRemove(void *data, wl_registry *registry, uint32_t name);

    static void onDataOffer(void *data, zwlr_data_control_device_v1 *device,
                            zwlr_data_control_offer_v1 *offer);
    static void onSelection(void *data, zwlr_data_control_device_v1 *device,
                            zwlr_data_control_offer_v1 *offer);
    static void onFinished(void *data, zwlr_data_control_device_v1 *device);
    static void onPrimarySelection(void *data, zwlr_data_control_device_v1 *device,
                                   zwlr_data_control_offer_v1 *offer);

    static void onOfferMime(void *data, zwlr_data_control_offer_v1 *offer, const char *mime_type);

    static void onSourceSend(void *data, zwlr_data_control_source_v1 *source,
                             const char *mime_type, int32_t fd);
    static void onSourceCancelled(void *data, zwlr_data_control_source_v1 *source);

    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    wl_seat *m_seat = nullptr;
    zwlr_data_control_manager_v1 *m_manager = nullptr;
    zwlr_data_control_device_v1 *m_device = nullptr;
    zwlr_data_control_source_v1 *m_activeSource = nullptr;
    QSocketNotifier *m_notifier = nullptr;

    QByteArray m_ownedUtf8;
    bool m_settingOwnSelection = false;
    std::function<bool()> m_ignorePredicate;
};

#endif // WAYLANDCLIPBOARD_H
