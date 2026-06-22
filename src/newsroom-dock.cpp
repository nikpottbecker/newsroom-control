#include "newsroom-dock.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <obs.h>
#include <util/platform.h>

#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTabWidget>
#include <QVBoxLayout>

#include <cstring>

namespace {
constexpr const char *GRAPHICS_SOURCE = "Newsroom Control | Graphics";
constexpr const char *PLAYBACK_SCENE = "Newsroom Control | Playback";
constexpr const char *PLAYBACK_SOURCE = "Newsroom Control | VLC";

void releaseSource(obs_source_t *source)
{
	if (source)
		obs_source_release(source);
}

obs_source_t *ensurePlaybackScene()
{
	obs_source_t *sceneSource = obs_get_source_by_name(PLAYBACK_SCENE);
	if (!sceneSource) {
		obs_scene_t *scene = obs_scene_create(PLAYBACK_SCENE);
		sceneSource = obs_source_get_ref(obs_scene_get_source(scene));
		obs_scene_release(scene);
	}
	return sceneSource;
}
} // namespace

NewsroomDock::NewsroomDock(QWidget *parent) : QWidget(parent)
{
	setObjectName("NewsroomControlDock");
	setMinimumWidth(360);
	ensurePluginAssets();
	initializeTransitions();

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(8, 8, 8, 8);
	auto *title = new QLabel("NEWSROOM CONTROL");
	title->setStyleSheet("font-size:18px;font-weight:800;padding:6px 2px;");
	layout->addWidget(title);
	auto *tabs = new QTabWidget();
	tabs->addTab(buildPlaybackTab(), "Playback");
	tabs->addTab(buildGraphicsTab(), "Grafiken");
	tabs->addTab(buildTransitionsTab(), "Übergänge");
	layout->addWidget(tabs, 1);

	refreshMedia();
}

NewsroomDock::~NewsroomDock()
{
	releaseSource(signatureTransition);
	releaseSource(breakingTransition);
}

QWidget *NewsroomDock::buildGraphicsTab()
{
	auto *page = new QWidget();
	auto *layout = new QVBoxLayout(page);
	auto *form = new QFormLayout();
	graphicTemplate = new QComboBox();
	graphicTemplate->addItem("Bauchbinde", "lower");
	graphicTemplate->addItem("Breaking News", "breaking");
	graphicTemplate->addItem("Ticker", "ticker");
	graphicTemplate->addItem("Quellenhinweis", "source");
	headline = new QLineEdit("Aktuelle Nachrichten");
	subline = new QLineEdit("Weitere Informationen folgen");
	sourceName = new QLineEdit("NEWSROOM");
	ticker = new QLineEdit("Aktuelle Meldungen - Quellen werden geprüft -");
	form->addRow("Vorlage", graphicTemplate);
	form->addRow("Überschrift", headline);
	form->addRow("Unterzeile", subline);
	form->addRow("Quelle", sourceName);
	form->addRow("Ticker", ticker);
	layout->addLayout(form);

	auto *buttons = new QHBoxLayout();
	auto *show = new QPushButton("EINBLENDEN");
	auto *hide = new QPushButton("AUSBLENDEN");
	show->setStyleSheet("QPushButton{background:#0878e8;color:white;font-weight:800;padding:12px;}");
	hide->setStyleSheet("QPushButton{background:#c61928;color:white;font-weight:800;padding:12px;}");
	connect(show, &QPushButton::clicked, this, [this] { updateGraphic(true); });
	connect(hide, &QPushButton::clicked, this, [this] { updateGraphic(false); });
	buttons->addWidget(show);
	buttons->addWidget(hide);
	layout->addLayout(buttons);
	graphicStatus = new QLabel("Grafik aus");
	layout->addWidget(graphicStatus);
	layout->addStretch();
	return page;
}

QWidget *NewsroomDock::buildPlaybackTab()
{
	auto *page = new QWidget();
	auto *layout = new QVBoxLayout(page);
	auto *folderRow = new QHBoxLayout();
	mediaFolder = new QLineEdit(configPath("media"));
	auto *browse = new QPushButton("Ordner…");
	connect(browse, &QPushButton::clicked, this, &NewsroomDock::chooseMediaFolder);
	folderRow->addWidget(mediaFolder, 1);
	folderRow->addWidget(browse);
	layout->addLayout(folderRow);
	mediaList = new QListWidget();
	layout->addWidget(mediaList, 1);

	auto *row = new QHBoxLayout();
	auto *refresh = new QPushButton("Aktualisieren");
	auto *cue = new QPushButton("CUE");
	auto *take = new QPushButton("TAKE");
	connect(refresh, &QPushButton::clicked, this, &NewsroomDock::refreshMedia);
	connect(cue, &QPushButton::clicked, this, &NewsroomDock::cueSelectedMedia);
	connect(take, &QPushButton::clicked, this, &NewsroomDock::takePlayback);
	cue->setStyleSheet("QPushButton{background:#0878e8;color:white;font-weight:800;padding:10px;}");
	take->setStyleSheet("QPushButton{background:#c61928;color:white;font-weight:800;padding:10px;}");
	row->addWidget(refresh);
	row->addWidget(cue);
	row->addWidget(take);
	layout->addLayout(row);
	playbackStatus = new QLabel("Bereit");
	layout->addWidget(playbackStatus);
	return page;
}

QWidget *NewsroomDock::buildTransitionsTab()
{
	auto *page = new QWidget();
	auto *layout = new QVBoxLayout(page);
	auto *signature = new QPushButton("NEWSROOM SIGNATURE");
	auto *breaking = new QPushButton("BREAKING NEWS");
	auto *fade = new QPushButton("STANDARD FADE");
	signature->setStyleSheet("QPushButton{background:#0878e8;color:white;font-weight:800;padding:14px;}");
	breaking->setStyleSheet("QPushButton{background:#c61928;color:white;font-weight:800;padding:14px;}");
	fade->setStyleSheet("QPushButton{font-weight:800;padding:14px;}");
	connect(signature, &QPushButton::clicked, this, [this] { selectTransition(signatureTransition, 900, "Signature aktiv"); });
	connect(breaking, &QPushButton::clicked, this, [this] { selectTransition(breakingTransition, 900, "Breaking aktiv"); });
	connect(fade, &QPushButton::clicked, this, &NewsroomDock::selectDefaultFade);
	layout->addWidget(signature);
	layout->addWidget(breaking);
	layout->addWidget(fade);
	transitionStatus = new QLabel("Standard Fade");
	layout->addWidget(transitionStatus);
	layout->addStretch();
	return page;
}

QString NewsroomDock::configPath(const QString &fileName) const
{
	char *base = obs_module_config_path("");
	QString result = QDir(QString::fromUtf8(base)).filePath(fileName);
	bfree(base);
	return result;
}

void NewsroomDock::ensurePluginAssets()
{
	QDir().mkpath(configPath("media"));
	const QString output = configPath("graphics-output.html");
	char *moduleFile = obs_module_file("graphics-output.html");
	if (moduleFile) {
		QFile::remove(output);
		QFile::copy(QString::fromUtf8(moduleFile), output);
		bfree(moduleFile);
	}
	writeGraphicState(false);
}

void NewsroomDock::initializeTransitions()
{
	auto createStinger = [](const char *name, const char *asset) {
		obs_source_t *source = obs_get_source_by_name(name);
		if (source)
			return source;
		char *file = obs_module_file(asset);
		if (!file)
			return static_cast<obs_source_t *>(nullptr);
		obs_data_t *settings = obs_data_create();
		obs_data_set_string(settings, "path", file);
		obs_data_set_int(settings, "transition_point", 450);
		obs_data_set_int(settings, "transition_point_type", 0);
		obs_data_set_bool(settings, "track_matte_enabled", false);
		source = obs_source_create("obs_stinger_transition", name, settings, nullptr);
		obs_data_release(settings);
		bfree(file);
		return source;
	};
	signatureTransition = createStinger("Newsroom Control | Signature", "transitions/newsroom-signature.webm");
	breakingTransition = createStinger("Newsroom Control | Breaking", "transitions/newsroom-breaking.webm");
}

void NewsroomDock::selectTransition(obs_source_t *transition, int duration, const QString &label)
{
	if (!transition) {
		transitionStatus->setText("Übergang konnte nicht geladen werden");
		return;
	}
	obs_frontend_set_current_transition(transition);
	obs_frontend_set_transition_duration(duration);
	transitionStatus->setText(label);
}

void NewsroomDock::selectDefaultFade()
{
	obs_frontend_source_list list{};
	obs_frontend_get_transitions(&list);
	for (size_t i = 0; i < list.sources.num; ++i) {
		obs_source_t *source = list.sources.array[i];
		if (strcmp(obs_source_get_id(source), "fade_transition") == 0) {
			obs_frontend_set_current_transition(source);
			obs_frontend_set_transition_duration(260);
			transitionStatus->setText("Standard Fade");
			break;
		}
	}
	obs_frontend_source_list_free(&list);
}

void NewsroomDock::writeGraphicState(bool visible)
{
	QJsonObject state{{"template", graphicTemplate ? graphicTemplate->currentData().toString() : "lower"},
			  {"headline", headline ? headline->text() : "Aktuelle Nachrichten"},
			  {"subline", subline ? subline->text() : "Weitere Informationen folgen"},
			  {"source", sourceName ? sourceName->text() : "NEWSROOM"},
			  {"ticker", ticker ? ticker->text() : "Aktuelle Meldungen"},
			  {"accent", graphicTemplate && graphicTemplate->currentData().toString() == "breaking" ? "#d71920" : "#0878e8"},
			  {"visible", visible}};
	QSaveFile file(configPath("graphics-state.json"));
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(state).toJson(QJsonDocument::Compact));
		file.commit();
	}
}

void NewsroomDock::ensureGraphicSourceInCurrentScene()
{
	obs_source_t *graphics = obs_get_source_by_name(GRAPHICS_SOURCE);
	if (!graphics) {
		obs_data_t *settings = obs_data_create();
		obs_data_set_bool(settings, "is_local_file", true);
		obs_data_set_string(settings, "local_file", configPath("graphics-output.html").toUtf8().constData());
		obs_data_set_int(settings, "width", 1920);
		obs_data_set_int(settings, "height", 1080);
		obs_data_set_int(settings, "fps", 30);
		obs_data_set_bool(settings, "shutdown", false);
		graphics = obs_source_create("browser_source", GRAPHICS_SOURCE, settings, nullptr);
		obs_data_release(settings);
	}
	obs_source_t *sceneSource = obs_frontend_get_current_scene();
	obs_scene_t *scene = obs_scene_from_source(sceneSource);
	if (scene && graphics) {
		obs_sceneitem_t *item = obs_scene_find_source(scene, GRAPHICS_SOURCE);
		if (!item)
			item = obs_scene_add(scene, graphics);
		if (item) {
			obs_sceneitem_set_visible(item, true);
			obs_sceneitem_set_order(item, OBS_ORDER_MOVE_TOP);
		}
	}
	releaseSource(sceneSource);
	releaseSource(graphics);
}

void NewsroomDock::updateGraphic(bool visible)
{
	if (visible)
		ensureGraphicSourceInCurrentScene();
	writeGraphicState(visible);
	graphicStatus->setText(visible ? "LIVE-GRAFIK AKTIV" : "Grafik aus");
	graphicStatus->setStyleSheet(visible ? "color:#ff4d5a;font-weight:800;" : "");
}

void NewsroomDock::chooseMediaFolder()
{
	const QString folder = QFileDialog::getExistingDirectory(this, "Medienordner wählen", mediaFolder->text());
	if (!folder.isEmpty()) {
		mediaFolder->setText(folder);
		refreshMedia();
	}
}

void NewsroomDock::refreshMedia()
{
	mediaList->clear();
	QDir dir(mediaFolder->text());
	const QStringList filters{"*.mp4", "*.mov", "*.mkv", "*.webm", "*.mxf", "*.avi", "*.mp3", "*.wav", "*.m4a"};
	for (const QString &file : dir.entryList(filters, QDir::Files, QDir::Name))
		mediaList->addItem(file);
	playbackStatus->setText(QString("%1 Medien bereit").arg(mediaList->count()));
}

QString NewsroomDock::selectedMediaPath() const
{
	return mediaList->currentItem() ? QDir(mediaFolder->text()).filePath(mediaList->currentItem()->text()) : QString();
}

void NewsroomDock::cueSelectedMedia()
{
	const QString file = selectedMediaPath();
	if (file.isEmpty()) {
		playbackStatus->setText("Bitte zuerst einen Clip auswählen");
		return;
	}
	obs_source_t *sceneSource = ensurePlaybackScene();
	obs_scene_t *scene = obs_scene_from_source(sceneSource);
	obs_source_t *vlc = obs_get_source_by_name(PLAYBACK_SOURCE);
	obs_data_t *settings = obs_data_create();
	obs_data_array_t *playlist = obs_data_array_create();
	obs_data_t *entry = obs_data_create();
	obs_data_set_string(entry, "value", file.toUtf8().constData());
	obs_data_array_push_back(playlist, entry);
	obs_data_set_array(settings, "playlist", playlist);
	obs_data_set_bool(settings, "loop", false);
	if (!vlc)
		vlc = obs_source_create("vlc_source", PLAYBACK_SOURCE, settings, nullptr);
	else
		obs_source_update(vlc, settings);
	if (scene && vlc && !obs_scene_find_source(scene, PLAYBACK_SOURCE))
		obs_scene_add(scene, vlc);
	obs_source_media_restart(vlc);
	obs_source_media_play_pause(vlc, true);
	obs_frontend_set_preview_program_mode(true);
	obs_frontend_set_current_preview_scene(sceneSource);
	playbackStatus->setText(QString("CUED: %1").arg(QFileInfo(file).fileName()));
	obs_data_release(entry);
	obs_data_array_release(playlist);
	obs_data_release(settings);
	releaseSource(vlc);
	releaseSource(sceneSource);
}

void NewsroomDock::takePlayback()
{
	obs_source_t *vlc = obs_get_source_by_name(PLAYBACK_SOURCE);
	if (!vlc) {
		playbackStatus->setText("Kein Clip in CUE");
		return;
	}
	obs_frontend_preview_program_trigger_transition();
	obs_source_media_play_pause(vlc, false);
	playbackStatus->setText("PLAYBACK AUF SENDUNG");
	releaseSource(vlc);
}
