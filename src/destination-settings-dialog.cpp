#include "destination-settings-dialog.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

DestinationSettingsDialog::DestinationSettingsDialog(const DestinationConfig &config, QWidget *parent)
	: QDialog(parent),
	  config_(config)
{
	setWindowTitle(QStringLiteral("%1 settings").arg(config.name));
	setMinimumWidth(360);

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
	serverUrl_->setPlaceholderText(QStringLiteral("rtmp://..."));

	streamKey_ = new QLineEdit(config.streamKey, this);
	streamKey_->setEchoMode(QLineEdit::Password);
	streamKey_->setPlaceholderText(QStringLiteral("Paste your stream key"));

	showKey_ = new QPushButton(QStringLiteral("Show"), this);
	showKey_->setCheckable(true);

	auto *keyRow = new QHBoxLayout();
	keyRow->addWidget(streamKey_, 1);
	keyRow->addWidget(showKey_);

	auto *form = new QFormLayout();
	form->addRow(QStringLiteral("Server"), serverMode_);
	form->addRow(QStringLiteral("Server URL"), serverUrl_);
	form->addRow(QStringLiteral("Stream key"), keyRow);

	auto *help = new QLabel(QStringLiteral("Copy the stream key%1 from your %2 dashboard. "
					       "It is saved on this computer only.")
					.arg(config.hasDefaultServer() ? QString() : QStringLiteral(" and server URL"),
					     config.name),
				this);
	help->setWordWrap(true);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);

	auto *layout = new QVBoxLayout(this);
	layout->addLayout(form);
	layout->addWidget(help);
	layout->addWidget(buttons);

	connect(serverMode_, &QComboBox::currentIndexChanged, this, &DestinationSettingsDialog::onServerModeChanged);
	connect(showKey_, &QPushButton::toggled, this, &DestinationSettingsDialog::onShowKeyToggled);
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	onServerModeChanged();
}

DestinationConfig DestinationSettingsDialog::config() const
{
	DestinationConfig result = config_;
	result.customServer = serverMode_->currentIndex() == 1;
	result.serverUrl = serverUrl_->text().trimmed();
	result.streamKey = streamKey_->text().trimmed();
	return result;
}

void DestinationSettingsDialog::onServerModeChanged()
{
	serverUrl_->setEnabled(serverMode_->currentIndex() == 1);
}

void DestinationSettingsDialog::onShowKeyToggled(bool show)
{
	streamKey_->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
	showKey_->setText(show ? QStringLiteral("Hide") : QStringLiteral("Show"));
}
