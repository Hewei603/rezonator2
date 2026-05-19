#include "RezoAIWindow.h"

#include "../core/ElementsCatalog.h"
#include "../core/Format.h"
#include "../io/SchemaWriterJson.h"
#include "../math/BeamParamsAtElemsFunction.h"
#include "../math/RoundTripCalculator.h"

#include <QApplication>
#include <QBoxLayout>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QSplitter>
#include <QTextBrowser>
#include <QTextEdit>
#include <QUrl>

namespace {

QString envText(const char* name, const QString& fallback = QString())
{
    auto value = qEnvironmentVariable(name);
    return value.isEmpty() ? fallback : value;
}

QString htmlEsc(const QString& text)
{
    return text.toHtmlEscaped().replace('\n', "<br>");
}

QString trimCodeFence(QString text)
{
    text = text.trimmed();
    if (text.startsWith("```"))
    {
        int firstNl = text.indexOf('\n');
        int lastFence = text.lastIndexOf("```");
        if (firstNl >= 0 && lastFence > firstNl)
            text = text.mid(firstNl + 1, lastFence - firstNl - 1).trimmed();
    }
    return text;
}

Z::Parameter* findParam(Schema* schema, const QString& elemId, const QString& alias)
{
    if (elemId.compare("schema", Qt::CaseInsensitive) == 0 ||
        elemId.compare("global", Qt::CaseInsensitive) == 0)
    {
        if (alias == "lambda")
            return &schema->wavelength();
        return schema->param(alias);
    }

    bool ok = false;
    int index = elemId.toInt(&ok);
    Element* elem = ok ? schema->element(index) : schema->element(elemId);
    return elem ? elem->params().byAlias(alias) : nullptr;
}

Element* findElement(Schema* schema, const QJsonObject& action)
{
    if (action.contains("index"))
        return schema->element(action["index"].toInt(-1));
    return schema->element(action["element"].toString());
}

QString paramLine(Z::Parameter* p)
{
    return QString("%1=%2").arg(p->alias(), p->value().displayStr());
}

} // namespace

RezoAIWindow::RezoAIWindow(Schema* schema) : SchemaMdiChild(schema)
{
    setTitleAndIcon(tr("Chat with RezoAI"), ":/toolbar/adjust");

    ensureSchemasDir();

    auto root = new QWidget;
    auto rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(8, 8, 8, 8);
    rootLayout->setSpacing(8);

    auto providerBox = new QWidget;
    auto providerLayout = new QFormLayout(providerBox);
    providerLayout->setContentsMargins(0, 0, 0, 0);
    _baseUrl = new QLineEdit(envText("REZOAI_BASE_URL", "https://api.openai.com/v1/chat/completions"));
    _model = new QLineEdit(envText("REZOAI_MODEL", "gpt-4.1-mini"));
    _apiKey = new QLineEdit(envText("REZOAI_API_KEY"));
    _apiKey->setEchoMode(QLineEdit::Password);
    _apiKeyVisibility = new QPushButton(tr("Show"));
    _apiKeyVisibility->setCheckable(true);
    _apiKeyVisibility->setFixedWidth(64);
    auto apiKeyRow = new QWidget;
    auto apiKeyLayout = new QHBoxLayout(apiKeyRow);
    apiKeyLayout->setContentsMargins(0, 0, 0, 0);
    apiKeyLayout->setSpacing(6);
    apiKeyLayout->addWidget(_apiKey, 1);
    apiKeyLayout->addWidget(_apiKeyVisibility);
    _autoSave = new QCheckBox(tr("Auto-save current .rez file after AI changes"));
    _autoSave->setChecked(true);
    providerLayout->addRow(tr("Provider URL"), _baseUrl);
    providerLayout->addRow(tr("Model"), _model);
    providerLayout->addRow(tr("API Key"), apiKeyRow);
    providerLayout->addRow(QString(), _autoSave);

    _chat = new QTextBrowser;
    _chat->setOpenExternalLinks(true);
    _chat->setMinimumHeight(260);

    _metrics = new QTextBrowser;
    _metrics->setMinimumHeight(120);
    _metrics->setMaximumHeight(210);

    auto splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(_chat);
    splitter->addWidget(_metrics);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);

    _input = new QTextEdit;
    _input->setAcceptRichText(false);
    _input->setPlaceholderText(tr("Describe the resonator target, for example: build a stable cavity and keep the beam radius at the crystal below 100 um."));
    _input->setMaximumHeight(90);

    _sendButton = new QPushButton(tr("Send"));
    _autoButton = new QPushButton(tr("Auto-optimize until satisfied"));
    _stopButton = new QPushButton(tr("Stop"));
    _stopButton->setEnabled(false);

    auto buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(_sendButton);
    buttons->addWidget(_autoButton);
    buttons->addWidget(_stopButton);

    rootLayout->addWidget(providerBox);
    rootLayout->addWidget(splitter, 1);
    rootLayout->addWidget(_input);
    rootLayout->addLayout(buttons);
    setContent(root);

    connect(_sendButton, &QPushButton::clicked, this, &RezoAIWindow::sendUserMessage);
    connect(_autoButton, &QPushButton::clicked, this, &RezoAIWindow::startAutoRun);
    connect(_stopButton, &QPushButton::clicked, this, &RezoAIWindow::stopAutoRun);
    connect(_apiKeyVisibility, &QPushButton::toggled, this, [this](bool visible) {
        _apiKey->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
        _apiKeyVisibility->setText(visible ? tr("Hide") : tr("Show"));
    });

    appendSystem(tr("RezoAI is ready. Only .rez files under %1 can be modified by the agent.").arg(QDir::toNativeSeparators(schemasDir())));
    updateAvailability();
    refreshMetrics();
}

void RezoAIWindow::schemaChanged(Schema*)
{
    updateAvailability();
    refreshMetrics();
}

void RezoAIWindow::schemaLoaded(Schema*)
{
    updateAvailability();
    refreshMetrics();
}

void RezoAIWindow::schemaSaved(Schema*)
{
    updateAvailability();
    refreshMetrics();
}

void RezoAIWindow::recalcRequired(Schema*)
{
    refreshMetrics();
}

QString RezoAIWindow::schemasDir() const
{
    QDir root(QCoreApplication::applicationDirPath());
    if (root.dirName().compare("bin", Qt::CaseInsensitive) == 0)
        root.cdUp();
    return root.absoluteFilePath("Schemas");
}

void RezoAIWindow::ensureSchemasDir()
{
    QDir dir(schemasDir());
    if (!dir.exists())
        QDir().mkpath(dir.absolutePath());
}

bool RezoAIWindow::schemaIsAllowed()
{
    if (schema()->fileName().isEmpty())
        return false;
    QFileInfo schemaFile(schema()->fileName());
    QDir allowed(schemasDir());
    QString rel = allowed.relativeFilePath(schemaFile.absoluteFilePath());
    return !rel.startsWith("..") && !QDir::isAbsolutePath(rel) &&
           schemaFile.suffix().compare("rez", Qt::CaseInsensitive) == 0;
}

void RezoAIWindow::updateAvailability()
{
    bool allowed = schemaIsAllowed();
    _sendButton->setEnabled(allowed && !_busy);
    _autoButton->setEnabled(allowed && !_busy);
    _input->setEnabled(allowed && !_busy);
    if (!allowed)
        _metrics->setHtml(tr("<b>RezoAI is not enabled for the current file.</b><br>Put the .rez file into <code>%1</code>, then open it from there.")
            .arg(QDir::toNativeSeparators(schemasDir())));
}

void RezoAIWindow::refreshMetrics()
{
    if (!schemaIsAllowed())
        return;
    _metrics->setPlainText(metricsText());
}

QString RezoAIWindow::metricsText()
{
    QString text;
    QTextStream stream(&text);
    stream << "Live calculation results\n";
    stream << "File: " << schema()->fileName() << "\n";
    stream << "Wavelength: " << schema()->wavelength().displayStr() << "\n";
    stream << "Elements: " << schema()->activeCount() << "/" << schema()->count() << "\n";

    if (schema()->isResonator())
    {
        auto stable = Calc::isStable(schema());
        stream << "Stability: T=" << (stable.T ? "stable" : "unstable")
               << ", S=" << (stable.S ? "stable" : "unstable") << "\n";
    }

    BeamParamsAtElemsFunction func(schema());
    func.calculate();
    if (!func.ok())
    {
        stream << "Beam radius: cannot calculate: " << func.errorText() << "\n";
        return text;
    }
    const auto results = func.results();
    for (const auto& row : results)
    {
        if (row.values.isEmpty())
            continue;
        const auto w = row.values.first();
        stream << row.element->displayLabel() << "  W(T/S)="
               << Z::Value::fromSi(w.T, Z::Units::mm()).displayStr()
               << " / " << Z::Value::fromSi(w.S, Z::Units::mm()).displayStr()
               << "\n";
    }
    return text;
}

QString RezoAIWindow::schemaContextText()
{
    QString text;
    QTextStream stream(&text);
    stream << "SCHEMA_FILE=" << schema()->fileName() << "\n";
    stream << "TITLE=" << schema()->title() << "\n";
    stream << "TRIP_TYPE=" << TripTypes::info(schema()->tripType()).alias() << "\n";
    stream << "WAVELENGTH=" << schema()->wavelength().value().toSi() << " m\n";
    stream << "ELEMENTS:\n";
    for (int i = 0; i < schema()->count(); i++)
    {
        auto elem = schema()->element(i);
        stream << i << ": label=" << elem->label()
               << ", type=" << elem->type()
               << ", title=" << elem->title()
               << ", disabled=" << (elem->disabled() ? "true" : "false")
               << ", params=[";
        QStringList params;
        for (auto p : elem->params())
            params << paramLine(p);
        stream << params.join(", ") << "]\n";
    }
    stream << "\n" << metricsText();
    return text;
}

QString RezoAIWindow::systemPrompt() const
{
    return QStringLiteral(
        "You are RezoAI, an optical resonator design agent embedded in Rezonator. "
        "Use the current schema context and live beam-radius/stability metrics to improve the resonator. "
        "Return ONLY a JSON object, no markdown. "
        "Schema changes must be expressed as actions. Supported actions: "
        "{\"type\":\"set_param\",\"element\":\"M1 or schema\",\"param\":\"R or L or lambda\",\"value_si\":0.1}, "
        "{\"type\":\"add_element\",\"element_type\":\"ElemCurveMirror\",\"label\":\"M1\",\"index\":0,\"params\":{\"R\":0.2,\"Alpha\":0}}, "
        "{\"type\":\"delete_element\",\"element\":\"M1\"}, "
        "{\"type\":\"set_trip_type\",\"trip_type\":\"SW|RR|SP\"}. "
        "For add_element params use SI values except dimensionless params. "
        "Set done=true only when the user's criteria are satisfied by the metrics. "
        "Use message to explain in Chinese what you changed. "
        "Available common element types: ElemCurveMirror, ElemFlatMirror, ElemEmptyRange, ElemThinLens, ElemMediumRange, ElemBrewsterInterface.");
}

QJsonArray RezoAIWindow::messageArray(const QString& userText)
{
    QJsonArray messages;
    QJsonObject systemMsg;
    systemMsg["role"] = QStringLiteral("system");
    systemMsg["content"] = systemPrompt();
    messages.append(systemMsg);
    QJsonObject contextMsg;
    contextMsg["role"] = QStringLiteral("user");
    contextMsg["content"] = QString(QStringLiteral("Current schema context:\n") + schemaContextText());
    messages.append(contextMsg);
    for (const auto& item : _history)
        messages.append(QJsonDocument::fromJson(item.toUtf8()).object());
    QJsonObject userMsg;
    userMsg["role"] = QStringLiteral("user");
    userMsg["content"] = userText;
    messages.append(userMsg);
    return messages;
}

void RezoAIWindow::appendUser(const QString& text)
{
    _chat->append(QString("<p><b>You:</b><br>%1</p>").arg(htmlEsc(text)));
}

void RezoAIWindow::appendAssistant(const QString& text)
{
    _chat->append(QString("<p><b>RezoAI:</b><br>%1</p>").arg(htmlEsc(text)));
}

void RezoAIWindow::appendSystem(const QString& text)
{
    _chat->append(QString("<p><span style='color:#9aa4b2'>%1</span></p>").arg(htmlEsc(text)));
}

void RezoAIWindow::setBusy(bool busy)
{
    _busy = busy;
    _sendButton->setEnabled(!_busy && schemaIsAllowed());
    _autoButton->setEnabled(!_busy && schemaIsAllowed());
    _stopButton->setEnabled(_autoRunning);
    _input->setEnabled(!_busy && schemaIsAllowed());
}

void RezoAIWindow::sendUserMessage()
{
    auto text = _input->toPlainText().trimmed();
    if (text.isEmpty())
        return;
    _input->clear();
    appendUser(text);
    requestProvider(text);
}

void RezoAIWindow::startAutoRun()
{
    auto text = _input->toPlainText().trimmed();
    if (text.isEmpty())
        text = tr("Use the current schema to build or tune the resonator until the stability and beam-radius criteria are satisfied.");
    _input->clear();
    _autoRunning = true;
    _autoStep = 0;
    appendUser(text);
    requestProvider(text);
}

void RezoAIWindow::stopAutoRun()
{
    _autoRunning = false;
    setBusy(false);
    appendSystem(tr("Auto-optimization stopped."));
}

void RezoAIWindow::requestProvider(const QString& userText)
{
    if (!schemaIsAllowed())
    {
        appendSystem(tr("The current schema is not under the Schemas folder, so RezoAI will not modify it."));
        return;
    }

    if (_apiKey->text().trimmed().isEmpty())
    {
        QStringList messages;
        bool changed = applyLocalFallback(userText, &messages);
        if (changed)
            afterSchemaEdited("RezoAI local fallback");
        appendAssistant(messages.join("\n"));
        if (_autoRunning)
            _autoRunning = false;
        return;
    }

    setBusy(true);
    QNetworkRequest request(QUrl(_baseUrl->text().trimmed()));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + _apiKey->text().trimmed()).toUtf8());

    QJsonObject responseFormat;
    responseFormat["type"] = QStringLiteral("json_object");
    QJsonObject body;
    body["model"] = _model->text().trimmed();
    body["messages"] = messageArray(userText);
    body["temperature"] = 0.2;
    body["response_format"] = responseFormat;
    auto reply = _network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, userText]{
        QByteArray bytes = reply->readAll();
        if (reply->error() != QNetworkReply::NoError)
        {
            appendAssistant(tr("Provider call failed: %1\n%2").arg(reply->errorString(), QString::fromUtf8(bytes)));
            setBusy(false);
            _autoRunning = false;
            reply->deleteLater();
            return;
        }
        handleProviderReply(bytes, userText);
        reply->deleteLater();
    });
}

void RezoAIWindow::handleProviderReply(const QByteArray& bytes, const QString& fallbackUserText)
{
    QJsonParseError parseError;
    auto doc = QJsonDocument::fromJson(bytes, &parseError);
    if (doc.isNull())
    {
        appendAssistant(tr("Provider returned invalid JSON: %1").arg(parseError.errorString()));
        setBusy(false);
        _autoRunning = false;
        return;
    }

    QString content;
    auto choices = doc.object()["choices"].toArray();
    if (!choices.isEmpty())
        content = choices.first().toObject()["message"].toObject()["content"].toString();
    if (content.isEmpty())
        content = QString::fromUtf8(bytes);

    QString jsonError;
    auto response = extractJsonObject(content, &jsonError);
    if (response.isEmpty() && !jsonError.isEmpty())
    {
        appendAssistant(tr("Unable to parse AI action JSON: %1\nRaw content:\n%2").arg(jsonError, content));
        setBusy(false);
        _autoRunning = false;
        return;
    }

    QJsonObject userHistory;
    userHistory["role"] = QStringLiteral("user");
    userHistory["content"] = fallbackUserText;
    QJsonObject assistantHistory;
    assistantHistory["role"] = QStringLiteral("assistant");
    assistantHistory["content"] = content;
    _history << QString::fromUtf8(QJsonDocument(userHistory).toJson(QJsonDocument::Compact));
    _history << QString::fromUtf8(QJsonDocument(assistantHistory).toJson(QJsonDocument::Compact));
    while (_history.size() > 12)
        _history.removeFirst();

    auto result = applyResponse(response);
    QString message = response["message"].toString();
    if (message.isEmpty())
        message = result.messages.join("\n");
    else if (!result.messages.isEmpty())
        message += "\n" + result.messages.join("\n");
    appendAssistant(message);

    if (result.changed)
        afterSchemaEdited("RezoAI provider actions");

    bool done = response["done"].toBool(false);
    if (_autoRunning && !done)
        continueAutoRun(message);
    else
    {
        _autoRunning = false;
        setBusy(false);
    }
}

void RezoAIWindow::continueAutoRun(const QString& observation)
{
    _autoStep++;
    if (_autoStep >= 8)
    {
        appendSystem(tr("Auto-optimization reached the 8-step limit and paused."));
        _autoRunning = false;
        setBusy(false);
        return;
    }
    setBusy(false);
    QString next = tr("Continue optimizing. Previous result: %1\nLatest live metrics:\n%2\nIf the criteria are satisfied, return done=true; otherwise return the next actions.")
        .arg(observation, metricsText());
    requestProvider(next);
}

QJsonObject RezoAIWindow::extractJsonObject(const QString& text, QString* error) const
{
    QString body = trimCodeFence(text);
    int start = body.indexOf('{');
    int end = body.lastIndexOf('}');
    if (start >= 0 && end > start)
        body = body.mid(start, end - start + 1);
    QJsonParseError parseError;
    auto doc = QJsonDocument::fromJson(body.toUtf8(), &parseError);
    if (doc.isNull() || !doc.isObject())
    {
        if (error)
            *error = parseError.errorString();
        return {};
    }
    return doc.object();
}

RezoAIWindow::AiActionResult RezoAIWindow::applyResponse(const QJsonObject& root)
{
    AiActionResult result;
    auto actions = root["actions"].toArray();
    for (const auto& item : actions)
        result.changed = applyAction(item.toObject(), &result.messages) || result.changed;
    return result;
}

bool RezoAIWindow::applyAction(const QJsonObject& action, QStringList* messages)
{
    const QString type = action["type"].toString();
    if (type == "set_trip_type")
    {
        bool ok = false;
        auto trip = TripTypes::find(action["trip_type"].toString(), &ok);
        if (!ok)
        {
            *messages << tr("Ignored unknown trip_type: %1").arg(action["trip_type"].toString());
            return false;
        }
        schema()->setTripType(trip);
        *messages << tr("Set trip type: %1").arg(action["trip_type"].toString());
        return true;
    }

    if (type == "set_param")
    {
        auto param = findParam(schema(), action["element"].toString(), action["param"].toString());
        if (!param)
        {
            *messages << tr("Parameter not found: %1.%2").arg(action["element"].toString(), action["param"].toString());
            return false;
        }
        double valueSi = action["value_si"].toDouble(Double::nan());
        if (std::isnan(valueSi))
        {
            *messages << tr("Invalid parameter value: %1.%2").arg(action["element"].toString(), action["param"].toString());
            return false;
        }
        Z::Param::setSi(param, valueSi);
        *messages << tr("Set parameter: %1.%2 = %3 SI").arg(action["element"].toString(), action["param"].toString()).arg(valueSi);
        return true;
    }

    if (type == "add_element")
    {
        auto elem = ElementsCatalog::instance().create(action["element_type"].toString());
        if (!elem)
        {
            *messages << tr("Unable to create element type: %1").arg(action["element_type"].toString());
            return false;
        }
        if (action.contains("label"))
            elem->setLabel(action["label"].toString());
        auto params = action["params"].toObject();
        for (auto it = params.constBegin(); it != params.constEnd(); ++it)
            if (auto p = elem->params().byAlias(it.key()); p)
                Z::Param::setSi(p, it.value().toDouble());
        int index = action["index"].toInt(-1);
        schema()->insertElements({elem}, index, Arg::RaiseEvents(true));
        *messages << tr("Added element: %1 %2").arg(elem->type(), elem->displayLabel());
        return true;
    }

    if (type == "delete_element")
    {
        auto elem = findElement(schema(), action);
        if (!elem)
        {
            *messages << tr("Element to delete not found: %1").arg(action["element"].toString());
            return false;
        }
        QString label = elem->displayLabel();
        schema()->deleteElements({elem}, Arg::RaiseEvents(true), Arg::FreeElem(true));
        *messages << tr("Deleted element: %1").arg(label);
        return true;
    }

    if (type == "evaluate")
    {
        *messages << tr("Live metrics refreshed.");
        refreshMetrics();
        return false;
    }

    *messages << tr("Ignored unknown AI action: %1").arg(type);
    return false;
}

bool RezoAIWindow::applyLocalFallback(const QString& userText, QStringList* messages)
{
    Q_UNUSED(userText)
    *messages << tr("No API key is configured, using the local fallback. To enable the real model agent, set REZOAI_API_KEY or fill in API Key in this window.");
    if (schema()->count() > 0)
    {
        *messages << tr("The current schema already has elements. The local fallback will not guess a complex optimization; configure a provider to let the model continue tuning.");
        return false;
    }

    schema()->setTripType(TripType::SW);
    auto m1 = ElementsCatalog::instance().create("ElemCurveMirror");
    auto d1 = ElementsCatalog::instance().create("ElemEmptyRange");
    auto m2 = ElementsCatalog::instance().create("ElemCurveMirror");
    if (!m1 || !d1 || !m2)
    {
        delete m1; delete d1; delete m2;
        *messages << tr("Local fallback failed to create a basic resonator.");
        return false;
    }
    m1->setLabel("M1");
    d1->setLabel("d1");
    m2->setLabel("M2");
    if (auto p = m1->params().byAlias("R")) Z::Param::setSi(p, 0.2);
    if (auto p = d1->params().byAlias("L")) Z::Param::setSi(p, 0.1);
    if (auto p = m2->params().byAlias("R")) Z::Param::setSi(p, 0.2);
    schema()->insertElements({m1, d1, m2}, -1, Arg::RaiseEvents(true));
    *messages << tr("Created a basic stable two-mirror cavity: M1 - d1 - M2. Configure a provider to continue goal-driven optimization.");
    return true;
}

void RezoAIWindow::afterSchemaEdited(const char* reason)
{
    schema()->events().raise(SchemaEvents::RecalRequred, reason);
    refreshMetrics();
    if (_autoSave->isChecked())
        saveCurrentSchema();
}

void RezoAIWindow::saveCurrentSchema()
{
    if (schema()->fileName().isEmpty())
        return;
    SchemaWriterJson writer(schema());
    writer.writeToFile(schema()->fileName());
    schema()->events().raise(SchemaEvents::Saved, "RezoAIWindow::saveCurrentSchema");
    if (!writer.report().isEmpty())
        appendSystem(tr("Messages while saving schema: %1").arg(writer.report().str()));
}
