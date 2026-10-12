#include "multistream-dock.hpp"

#include <QCheckBox>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSvgRenderer>
#include <QTimer>
#include <QVBoxLayout>

#include <obs-module.h>
#include <plugin-support.h>

#include "destination-settings-dialog.hpp"
#include "settings-store.hpp"

namespace {

constexpr int LOGO_SIZE = 20;
constexpr int GEAR_ICON_SIZE = 16;
constexpr int MAIN_SERVICE_POLL_MS = 2000;
// Logos are a few KB; refuse anything big rather than hand it to an image decoder.
constexpr qint64 MAX_LOGO_BYTES = 512 * 1024;

// A plain cog: a toothed ring (dashed stroke) around a hollow center.
const char *GEAR_SVG_TEMPLATE =
	"<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 24 24' fill='none' stroke='%1'>"
	"<circle cx='12' cy='12' r='9' stroke-width='3' stroke-dasharray='1.77 1.77'/>"
	"<circle cx='12' cy='12' r='6.5' stroke-width='2.5'/>"
	"<circle cx='12' cy='12' r='2.5' stroke-width='2'/>"
	"</svg>";

QString dotStyle(ExtraStreams::State state)
{
	const char *color = "#7a7a7a";
	switch (state) {
	case ExtraStreams::State::Connecting:
	case ExtraStreams::State::Reconnecting:
		color = "#e0b030";
		break;
	case ExtraStreams::State::Live:
		color = "#3fb950";
		break;
	case ExtraStreams::State::Error:
		color = "#e5484d";
		break;
	case ExtraStreams::State::Idle:
		break;
	}
	return QStringLiteral("background-color: %1; border-radius: 5px;").arg(color);
}

QPixmap renderSvg(QSvgRenderer &renderer, int size, qreal devicePixelRatio)
{
	QPixmap pixmap(QSize(size, size) * devicePixelRatio);
	pixmap.fill(Qt::transparent);
	pixmap.setDevicePixelRatio(devicePixelRatio);

	QPainter painter(&pixmap);
	renderer.render(&painter, QRectF(0, 0, size, size));
	return pixmap;
}

QIcon makeGearIcon(const QColor &color, qreal devicePixelRatio)
{
	const QByteArray svg = QString::fromLatin1(GEAR_SVG_TEMPLATE).arg(color.name()).toUtf8();
	QSvgRenderer renderer(svg);
	return QIcon(renderSvg(renderer, GEAR_ICON_SIZE, devicePixelRatio));
}

// Looks for <plugin data>/icons/<name>.svg, then .png. Returns a null pixmap if neither exists.
QPixmap loadLogo(const QString &name, qreal devicePixelRatio)
{
	for (const char *ext : {"svg", "png"}) {
		const QByteArray relative = QStringLiteral("icons/%1.%2").arg(name, ext).toUtf8();
		char *path = obs_module_file(relative.constData());
		if (!path)
			continue;

		const QString filePath = QString::fromUtf8(path);
		bfree(path);

		if (QFileInfo(filePath).size() > MAX_LOGO_BYTES)
			continue;

		if (QString::fromLatin1(ext) == "svg") {
			QSvgRenderer renderer(filePath);
			if (renderer.isValid())
				return renderSvg(renderer, LOGO_SIZE, devicePixelRatio);
			continue;
		}

		QPixmap pixmap(filePath);
		if (!pixmap.isNull()) {
			pixmap = pixmap.scaled(QSize(LOGO_SIZE, LOGO_SIZE) * devicePixelRatio, Qt::KeepAspectRatio,
					       Qt::SmoothTransformation);
			pixmap.setDevicePixelRatio(devicePixelRatio);
			return pixmap;
		}
	}
	return QPixmap();
}

} // namespace

MultistreamDock::MultistreamDock(QWidget *parent) : QWidget(parent), streams_(this)
{
	std::vector<DestinationConfig> configs;
	for (const Platform &platform : PLATFORMS) {
		DestinationConfig config;
		config.id = QString::fromUtf8(platform.id);
		config.name = QString::fromUtf8(platform.name);
		config.keyLink = QString::fromUtf8(platform.keyLink);
		if (platform.defaultServer)
			config.defaultServer = QString::fromUtf8(platform.defaultServer);
		configs.push_back(config);
	}
	const bool needsResave = SettingsStore::load(configs);
	// Re-saving upgrades a key an older version stored unprotected.
	if (needsResave)
		SettingsStore::save(configs);

	gearIcon_ = makeGearIcon(palette().buttonText().color(), devicePixelRatioF());

	auto *layout = new QVBoxLayout(this);

	rowsContainer_ = new QWidget(this);
	auto *rowsLayout = new QVBoxLayout(rowsContainer_);
	rowsLayout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(rowsContainer_);

	hintLabel_ = new QLabel(this);
	hintLabel_->setWordWrap(true);
	hintLabel_->setEnabled(false);
	layout->addWidget(hintLabel_);
	layout->addStretch();

	// Row lambdas capture indices, so the vector must never reallocate.
	rows_.reserve(configs.size());
	for (const DestinationConfig &config : configs)
		addRow(config);

	connect(&streams_, &ExtraStreams::stateChanged, this, &MultistreamDock::onExtraState);

	streamingActive_ = obs_frontend_streaming_active();
	refreshMainService();

	pollTimer_ = new QTimer(this);
	// A hidden dock has nobody to show the result to, so it skips the check and showEvent catches up.
	connect(pollTimer_, &QTimer::timeout, this, [this] {
		if (isVisible())
			refreshMainService();
	});
	pollTimer_->start(MAIN_SERVICE_POLL_MS);

	obs_frontend_add_event_callback(frontendCallback, this);
}

MultistreamDock::~MultistreamDock()
{
	obs_frontend_remove_event_callback(frontendCallback, this);
}

void MultistreamDock::showEvent(QShowEvent *event)
{
	QWidget::showEvent(event);
	refreshMainService();
}

void MultistreamDock::changeEvent(QEvent *event)
{
	QWidget::changeEvent(event);

	// The gear is drawn in the theme's text color, so redraw it when the user switches themes.
	if (event->type() == QEvent::PaletteChange) {
		gearIcon_ = makeGearIcon(palette().buttonText().color(), devicePixelRatioF());
		for (Row &row : rows_)
			row.settingsButton->setIcon(gearIcon_);
	}
}

void MultistreamDock::frontendCallback(enum obs_frontend_event event, void *data)
{
	auto *dock = static_cast<MultistreamDock *>(data);
	QMetaObject::invokeMethod(
		dock, [dock, event] { dock->onFrontendEvent(event); }, Qt::QueuedConnection);
}

void MultistreamDock::addRow(const DestinationConfig &config)
{
	const size_t index = rows_.size();

	Row row;
	row.config = config;

	const qreal dpr = rowsContainer_->devicePixelRatioF();

	row.statusDot = new QFrame(rowsContainer_);
	row.statusDot->setFixedSize(10, 10);

	auto *logo = new QLabel(rowsContainer_);
	logo->setFixedSize(LOGO_SIZE, LOGO_SIZE);
	const QPixmap logoPixmap = loadLogo(config.id, dpr);
	if (!logoPixmap.isNull())
		logo->setPixmap(logoPixmap);

	row.statusLabel = new QLabel(rowsContainer_);
	row.statusLabel->setEnabled(false);

	row.toggle = new QCheckBox(rowsContainer_);
	connect(row.toggle, &QCheckBox::toggled, this, [this, index](bool checked) {
		rows_[index].config.enabled = checked;
		saveSettings();
		updateHint();
	});

	row.settingsButton = new QPushButton(rowsContainer_);
	row.settingsButton->setIcon(gearIcon_);
	row.settingsButton->setIconSize(QSize(GEAR_ICON_SIZE, GEAR_ICON_SIZE));
	row.settingsButton->setFixedSize(32, 28);
	connect(row.settingsButton, &QPushButton::clicked, this, [this, index] { openSettings(index); });

	auto *nameLabel = new QLabel(config.name, rowsContainer_);

	auto *rowLayout = new QHBoxLayout();
	rowLayout->addWidget(row.statusDot);
	rowLayout->addWidget(logo);
	rowLayout->addWidget(nameLabel, 1);
	rowLayout->addWidget(row.statusLabel);
	rowLayout->addWidget(row.toggle);
	rowLayout->addWidget(row.settingsButton);
	static_cast<QVBoxLayout *>(rowsContainer_->layout())->addLayout(rowLayout);

	rows_.push_back(row);
	applyRow(rows_.back());
}

void MultistreamDock::applyRow(Row &row)
{
	row.isMain = !main_.platformId.isEmpty() && row.config.id == main_.platformId;
	const bool configured = row.config.isConfigured();

	row.statusDot->setStyleSheet(dotStyle(streamingActive_ ? row.state : ExtraStreams::State::Idle));

	QString text;
	QString tooltip;
	if (streamingActive_ && row.state != ExtraStreams::State::Idle) {
		switch (row.state) {
		case ExtraStreams::State::Connecting:
			text = QStringLiteral("Connecting...");
			break;
		case ExtraStreams::State::Live:
			text = QStringLiteral("Live");
			break;
		case ExtraStreams::State::Reconnecting:
			text = QStringLiteral("Reconnecting...");
			break;
		case ExtraStreams::State::Error:
			text = QStringLiteral("Error");
			tooltip = row.message;
			break;
		case ExtraStreams::State::Idle:
			break;
		}
	} else if (row.isMain || configured) {
		text = QStringLiteral("Ready");
	} else {
		text = QStringLiteral("Not set up");
	}
	row.statusLabel->setText(text);
	row.statusLabel->setToolTip(tooltip);

	const QSignalBlocker blocker(row.toggle);
	if (row.isMain) {
		// The main stream always goes out through OBS's own settings.
		row.toggle->setChecked(true);
		row.toggle->setEnabled(false);
		row.toggle->setToolTip(QStringLiteral("Streams with your OBS settings"));
		row.settingsButton->setEnabled(false);
		row.settingsButton->setToolTip(QStringLiteral("Set up in OBS Settings > Stream"));
	} else {
		row.toggle->setChecked(configured && row.config.enabled);
		row.toggle->setEnabled(configured && !streamingActive_);
		row.toggle->setToolTip(configured ? QString() : QStringLiteral("Add a stream key first"));
		row.settingsButton->setEnabled(!streamingActive_);
		row.settingsButton->setToolTip(QStringLiteral("%1 settings").arg(row.config.name));
	}
}

void MultistreamDock::applyAllRows()
{
	for (Row &row : rows_)
		applyRow(row);
	updateHint();
}

void MultistreamDock::updateHint()
{
	int extras = 0;
	for (const Row &row : rows_)
		extras += (!row.isMain && row.config.enabled && row.config.isConfigured()) ? 1 : 0;

	QString text;
	if (!main_.hasKey)
		text = QStringLiteral("No main stream set up. Choose a service in OBS Settings > Stream.");
	else
		text = QStringLiteral("Main stream: %1 (from OBS Settings > Stream).").arg(main_.displayName);

	if (extras > 0)
		text += QStringLiteral("\nStart Streaming also sends to %1 extra destination%2.")
				.arg(extras)
				.arg(extras == 1 ? "" : "s");
	hintLabel_->setText(text);
}

void MultistreamDock::openSettings(size_t index)
{
	Row &row = rows_[index];
	const bool wasConfigured = row.config.isConfigured();

	DestinationSettingsDialog dialog(row.config, this);
	if (dialog.exec() != QDialog::Accepted)
		return;

	row.config = dialog.config();
	// A newly set-up destination starts out switched on.
	if (!wasConfigured && row.config.isConfigured())
		row.config.enabled = true;

	saveSettings();
	applyAllRows();
}

void MultistreamDock::saveSettings()
{
	std::vector<DestinationConfig> configs;
	for (const Row &row : rows_)
		configs.push_back(row.config);
	SettingsStore::save(configs);
}

void MultistreamDock::refreshMainService()
{
	// The main service can't change mid-stream, and rows show live state then.
	if (streamingActive_)
		return;

	const MainService latest = readMainService();
	if (latest.signature == main_.signature)
		return;

	main_ = latest;
	applyAllRows();
}

void MultistreamDock::setMainState(ExtraStreams::State state)
{
	for (Row &row : rows_) {
		if (row.isMain) {
			row.state = state;
			row.message.clear();
		}
	}
}

void MultistreamDock::startExtras()
{
	std::vector<DestinationConfig> targets;
	for (Row &row : rows_) {
		if (row.isMain || !row.config.enabled || !row.config.isConfigured())
			continue;
		row.state = ExtraStreams::State::Connecting;
		targets.push_back(row.config);
	}

	if (!targets.empty())
		streams_.start(targets);
}

void MultistreamDock::onFrontendEvent(int event)
{
	switch (event) {
	case OBS_FRONTEND_EVENT_STREAMING_STARTING:
		// Settle which row is the main one before locking in the streaming state.
		refreshMainService();
		streamingActive_ = true;
		setMainState(ExtraStreams::State::Connecting);
		applyAllRows();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STARTED:
		setMainState(ExtraStreams::State::Live);
		startExtras();
		applyAllRows();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STOPPING:
		streams_.stop();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STOPPED:
		streams_.release();
		streamingActive_ = false;
		for (Row &row : rows_) {
			row.state = ExtraStreams::State::Idle;
			row.message.clear();
		}
		main_.signature.clear();
		refreshMainService();
		applyAllRows();
		break;
	case OBS_FRONTEND_EVENT_PROFILE_CHANGED:
	case OBS_FRONTEND_EVENT_FINISHED_LOADING:
		refreshMainService();
		break;
	case OBS_FRONTEND_EVENT_EXIT:
		streams_.stop();
		streams_.release();
		break;
	default:
		break;
	}
}

void MultistreamDock::onExtraState(const QString &id, ExtraStreams::State state, const QString &message)
{
	for (Row &row : rows_) {
		if (row.config.id != id)
			continue;
		row.state = state;
		row.message = Validation::redact(message, row.config.streamKey);
		applyRow(row);
	}
}
