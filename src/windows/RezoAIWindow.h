#ifndef REZO_AI_WINDOW_H
#define REZO_AI_WINDOW_H

#include "SchemaWindows.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QPointer>

QT_BEGIN_NAMESPACE
class QCheckBox;
class QLineEdit;
class QPushButton;
class QTextBrowser;
class QTextEdit;
class QTimer;
QT_END_NAMESPACE

class RezoAIWindow : public SchemaMdiChild
{
    Q_OBJECT

public:
    static RezoAIWindow* create(Schema* schema) { return new RezoAIWindow(schema); }

    explicit RezoAIWindow(Schema* schema);

    void schemaChanged(Schema*) override;
    void schemaLoaded(Schema*) override;
    void schemaSaved(Schema*) override;
    void recalcRequired(Schema*) override;

private slots:
    void sendUserMessage();
    void startAutoRun();
    void stopAutoRun();

private:
    struct AiActionResult
    {
        bool changed = false;
        QStringList messages;
    };

    QTextBrowser *_chat = nullptr;
    QTextEdit *_input = nullptr;
    QTextBrowser *_metrics = nullptr;
    QLineEdit *_baseUrl = nullptr;
    QLineEdit *_model = nullptr;
    QLineEdit *_apiKey = nullptr;
    QPushButton *_apiKeyVisibility = nullptr;
    QCheckBox *_autoSave = nullptr;
    QPushButton *_sendButton = nullptr;
    QPushButton *_autoButton = nullptr;
    QPushButton *_stopButton = nullptr;

    QNetworkAccessManager _network;
    QStringList _history;
    bool _busy = false;
    bool _autoRunning = false;
    int _autoStep = 0;

    QString schemasDir() const;
    bool schemaIsAllowed();
    void ensureSchemasDir();
    void updateAvailability();
    void refreshMetrics();
    QString metricsText();
    QString schemaContextText();
    QString systemPrompt() const;
    QJsonArray messageArray(const QString& userText);

    void appendUser(const QString& text);
    void appendAssistant(const QString& text);
    void appendSystem(const QString& text);
    void setBusy(bool busy);
    void requestProvider(const QString& userText);
    void handleProviderReply(const QByteArray& bytes, const QString& fallbackUserText);
    void continueAutoRun(const QString& observation);

    QJsonObject extractJsonObject(const QString& text, QString* error) const;
    AiActionResult applyResponse(const QJsonObject& root);
    bool applyAction(const QJsonObject& action, QStringList* messages);
    bool applyLocalFallback(const QString& userText, QStringList* messages);
    void afterSchemaEdited(const char* reason);
    void saveCurrentSchema();
};

#endif // REZO_AI_WINDOW_H
