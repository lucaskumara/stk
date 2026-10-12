#include "destination-settings-dialog.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "secret-store.hpp"

namespace {
// A revealed key could end up on stream if OBS is capturing this window, so it hides itself again.
constexpr int REVEAL_KEY_MS = 10000;
} // namespace

DestinationSettingsDialog::DestinationSettingsDialog(const DestinationConfig &config, QWidget *parent)
	: QDialog(parent),
	  config_(config)
{
	setWindowTitle(QStringLiteral("%1 settings").arg(config.name));
	setMinimumWidth(380);

	serverMode_ = new QComboBox(this);
	serverMode_->addItem(QStringLiteral("Auto (recommended)"));
	serverMode_->addItem(QStringLiteral("Custom"));
	if (config.hasDefaultServer()) {
		serverMode_->setCurrentIndex(config.customServer ? 1 : 0);
	} else {
		// Nothing to auto-fill, so the user always supplies the server.
		serverMode_->setCurrentIndex(1);
		serverMode_->setEnabled(false);
	}

	serverUrl_ = new QLineEdit(config.serverUrl, this);
	serverUrl_->setPlaceholderText(QStringLiteral("rtmps://..."));
	serverUrl_->setMaxLength(Validation::MAX_URL_LENGTH);

	streamKey_ = new QLineEdit(config.streamKey, this);
	streamKey_->setEchoMode(QLineEdit::Password);
	streamKey_->setPlaceholderText(QStringLiteral("Paste your stream key"));
	streamKey_->setMaxLength(Validation::MAX_KEY_LENGTH);
	streamKey_->setInputMethodHints(Qt::ImhHiddenText | Qt::ImhNoPredictiveText | Qt::ImhNoAutoUppercase);

	showKey_ = new QPushButton(QStringLiteral("Show"), this);
	showKey_->setCheckable(true);

	rehideTimer_ = new QTimer(this);
	rehideTimer_->setSingleShot(true);
	rehideTimer_->setInterval(REVEAL_KEY_MS);

	auto *keyRow = new QHBoxLayout();
	keyRow->addWidget(streamKey_, 1);
	keyRow->addWidget(showKey_);

	auto *form = new QFormLayout();
	form->addRow(QStringLiteral("Server"), serverMode_);
	form->addRow(QStringLiteral("Server URL"), serverUrl_);
	form->addRow(QStringLiteral("Stream key"), keyRow);

	// keyLink is one of the fixed addresses in PLATFORMS, never user input.
	const QString where = config.keyLink.isEmpty()
				      ? QStringLiteral("your %1 dashboard").arg(config.name)
				      : QStringLiteral("your <a href=\"%1\">%2 dashboard</a>").arg(config.keyLink, config.name);
	auto *help = new QLabel(QStringLiteral("Copy the stream key%1 from %2. %3")
					.arg(config.hasDefaultServer() ? QString() : QStringLiteral(" and server URL"), where,
					     SecretStore::isEncrypted()
						     ? QStringLiteral("The key is stored encrypted on this computer.")
						     : QStringLiteral("The key is stored on this computer.")),
				this);
	help->setWordWrap(true);
	help->setTextFormat(Qt::RichText);
	help->setOpenExternalLinks(true);

	warningLabel_ = new QLabel(this);
	warningLabel_->setWordWrap(true);
	warningLabel_->setText(QStringLiteral("This address is not encrypted, so your stream key would be sent in "
					      "plain text. Use an rtmps:// address if your platform offers one."));
	warningLabel_->hide();

	errorLabel_ = new QLabel(this);
	errorLabel_->setWordWrap(true);
	errorLabel_->setStyleSheet(QStringLiteral("color: #e5484d;"));
	errorLabel_->hide();

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);

	auto *layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(help);
	layout->addWidget(warningLabel_);
	layout->addWidget(errorLabel_);
	layout->addWidget(buttons);

	connect(serverMode_, &QComboBox::currentIndexChanged, this, &DestinationSettingsDialog::onServerModeChanged);
	connect(serverUrl_, &QLineEdit::textChanged, this, [this] { updateUnencryptedWarning(); });
	connect(showKey_, &QPushButton::toggled, this, &DestinationSettingsDialog::onShowKeyToggled);
	connect(rehideTimer_, &QTimer::timeout, this, [this] { showKey_->setChecked(false); });
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	onServerModeChanged();
}

DestinationConfig DestinationSettingsDialog::config() const
{
	DestinationConfig result = config_;
	result.customServer = usingCustomServer();
	result.serverUrl = serverUrl_->text().trimmed();
	result.streamKey = streamKey_->text().trimmed();
	return result;
}

bool DestinationSettingsDialog::usingCustomServer() const
{
	return serverMode_->currentIndex() == 1;
}

void DestinationSettingsDialog::accept()
{
	const DestinationConfig entered = config();

	// An empty key is allowed: it clears the destination.
	if (!entered.streamKey.isEmpty()) {
		QString problem = Validation::checkStreamKey(entered.streamKey);
		if (problem.isEmpty() && entered.customServer)
			problem = Validation::checkServerUrl(entered.serverUrl);

		if (!problem.isEmpty()) {
			errorLabel_->setText(problem);
			errorLabel_->show();
			return;
		}
	}

	QDialog::accept();
}

void DestinationSettingsDialog::onServerModeChanged()
{
	serverUrl_->setEnabled(usingCustomServer());
	errorLabel_->hide();
	updateUnencryptedWarning();
}

void DestinationSettingsDialog::updateUnencryptedWarning()
{
	const bool plain = usingCustomServer() && serverUrl_->text().trimmed().toLower().startsWith("rtmp://");
	warningLabel_->setVisible(plain);
}

void DestinationSettingsDialog::onShowKeyToggled(bool show)
{
	streamKey_->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
	showKey_->setText(show ? QStringLiteral("Hide") : QStringLiteral("Show"));

	if (show)
		rehideTimer_->start();
	else
		rehideTimer_->stop();
}
