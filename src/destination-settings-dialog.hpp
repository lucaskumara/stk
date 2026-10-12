#pragma once

#include <QDialog>

#include "destination-config.hpp"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;

class DestinationSettingsDialog : public QDialog {
	Q_OBJECT

public:
	DestinationSettingsDialog(const DestinationConfig &config, QWidget *parent = nullptr);

	DestinationConfig config() const;

	// Only closes the dialog if what was entered passes validation.
	void accept() override;

private slots:
	void onServerModeChanged();
	void onShowKeyToggled(bool show);

private:
	bool usingCustomServer() const;
	void updateUnencryptedWarning();

	DestinationConfig config_;
	QComboBox *serverMode_;
	QLineEdit *serverUrl_;
	QLineEdit *streamKey_;
	QPushButton *showKey_;
	QLabel *warningLabel_;
	QLabel *errorLabel_;
	QTimer *rehideTimer_;
};
