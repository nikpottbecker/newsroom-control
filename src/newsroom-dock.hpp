#pragma once

#include <QWidget>
#include <QString>
#include <obs.h>

class QComboBox;
class QLineEdit;
class QListWidget;
class QLabel;

class NewsroomDock : public QWidget {
	Q_OBJECT

public:
	explicit NewsroomDock(QWidget *parent = nullptr);
	~NewsroomDock() override;

private:
	QWidget *buildGraphicsTab();
	QWidget *buildPlaybackTab();
	QWidget *buildTransitionsTab();
	void chooseMediaFolder();
	void refreshMedia();
	void cueSelectedMedia();
	void takePlayback();
	void updateGraphic(bool visible);
	void writeGraphicState(bool visible);
	void ensureGraphicSourceInCurrentScene();
	void ensurePluginAssets();
	void initializeTransitions();
	void selectTransition(obs_source_t *transition, int duration, const QString &label);
	void selectDefaultFade();
	QString configPath(const QString &fileName) const;
	QString selectedMediaPath() const;

	QComboBox *graphicTemplate = nullptr;
	QLineEdit *headline = nullptr;
	QLineEdit *subline = nullptr;
	QLineEdit *sourceName = nullptr;
	QLineEdit *ticker = nullptr;
	QLabel *graphicStatus = nullptr;
	QLineEdit *mediaFolder = nullptr;
	QListWidget *mediaList = nullptr;
	QLabel *playbackStatus = nullptr;
	QLabel *transitionStatus = nullptr;
	obs_source_t *signatureTransition = nullptr;
	obs_source_t *breakingTransition = nullptr;
};
