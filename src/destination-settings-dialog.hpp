#pragma once

#include <QDialog>

#include "destination-config.hpp"

class QComboBox;
class QLineEdit;
class QPushButton;

class DestinationSettingsDialog : public QDialog {
	Q_OBJECT

public:
	DestinationSettingsDialog(const DestinationConfig &config, QWidget *parent = nullptr);

	DestinationConfig config() const;

private slots:
	void onServerModeChanged();
	void onShowKeyToggled(bool show);

private:
	DestinationConfig config_;
	QComboBox *serverMode_;
	QLineEdit *serverUrl_;
	QLineEdit *streamKey_;
	QPushButton *showKey_;
};
