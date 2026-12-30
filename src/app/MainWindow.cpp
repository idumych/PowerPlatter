// Copyright 2026, Ian Dumych. MIT licence.
#include "MainWindow.h"

#include "DiskLight.h"
#include "Settings.h"

#if __has_include(<AboutWindow.h>)
#	include <AboutWindow.h>
#else
#	include <private/interface/AboutWindow.h>
#endif
#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <CheckBox.h>
#ifndef APP_COSMOE
#	include <Deskbar.h>
#endif
#include <Entry.h>
#include <File.h>
#include <FilePanel.h>
#include <LayoutBuilder.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Slider.h>
#include <StringView.h>

#include <Directory.h>
#include <String.h>

#include <filesystem>
#include <stdlib.h>
#include <string.h>

static const uint32 kMsgPickSet = 'pset';
static const uint32 kMsgOtherFolder = 'ofld';
static const uint32 kMsgRandomize = 'rand';
static const uint32 kMsgAmbience = 'ambi';
static const uint32 kMsgVolume = 'volm';
static const uint32 kMsgThreshold = 'thrs';
static const uint32 kMsgAge = 'age ';
static const uint32 kMsgToggleLight = 'lght';


// The sound sets: next to the binary while developing, in the package's
// data folder when installed (Renku and V\OS: apps/../data, the AppImage:
// usr/bin/../share).
static std::string
FindSoundsDirectory()
{
	app_info info;
	BPath app;
	if (be_app->GetAppInfo(&info) != B_OK || app.SetTo(&info.ref) != B_OK)
		return "";
	namespace fs = std::filesystem;
	fs::path dir = fs::path(app.Path()).parent_path();
	for (const fs::path& candidate : {dir / "sounds",
			dir / ".." / "data" / "PowerPlatter" / "sounds",
			dir / ".." / "share" / "PowerPlatter" / "sounds"}) {
		std::error_code error;
		if (fs::is_directory(candidate, error))
			return fs::canonical(candidate, error).string();
	}
	return "";
}


static float
Percent(BSlider* slider)
{
	return slider->Value() / 100.0f;
}


MainWindow::MainWindow(const BMessage& settings)
	:
	BWindow(BRect(100, 100, 420, 420), "PowerPlatter", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS
			| B_QUIT_ON_WINDOW_CLOSE),
	fEngine(BMessenger(this)),
	fSoundsDir(FindSoundsDirectory())
{
	BMenuBar* menuBar = new BMenuBar("menu");
	BMenu* appMenu = new BMenu("PowerPlatter");
	appMenu->AddItem(new BMenuItem("About PowerPlatter",
		new BMessage(B_ABOUT_REQUESTED)));
	appMenu->AddSeparatorItem();
	appMenu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED),
		'Q'));
	menuBar->AddItem(appMenu);
	BMenu* driveMenu = new BMenu("Drive");
	driveMenu->AddItem(new BMenuItem("Randomize",
		new BMessage(kMsgRandomize), 'R'));
	driveMenu->AddItem(new BMenuItem("Other sound folder" B_UTF8_ELLIPSIS,
		new BMessage(kMsgOtherFolder), 'O'));
#ifndef APP_COSMOE
	driveMenu->AddSeparatorItem();
	fLightItem = new BMenuItem("Show light in Deskbar",
		new BMessage(kMsgToggleLight));
	driveMenu->AddItem(fLightItem);
#endif
	menuBar->AddItem(driveMenu);

	fSetMenu = new BPopUpMenu("Choose a drive");
	fSetField = new BMenuField("set", "Drive:", fSetMenu);
	fSetLabel = new BStringView("setlabel", "");
	fSetLabel->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);

	fAmbience = new BCheckBox("ambience", "Drive ambience",
		new BMessage(kMsgAmbience));
	fVolume = new BSlider("volume", "Volume", new BMessage(kMsgVolume), 0,
		100, B_HORIZONTAL);
	fThreshold = new BSlider("threshold", "", new BMessage(kMsgThreshold), 1,
		100, B_HORIZONTAL);
	fAge = new BSlider("age", "", new BMessage(kMsgAge), 0, 100,
		B_HORIZONTAL);
	for (BSlider* slider : {fVolume, fThreshold, fAge}) {
		slider->SetModificationMessage(new BMessage(*slider->Message()));
		slider->SetHashMarks(B_HASH_MARKS_NONE);
	}

	PowerPlatterLight* light = new PowerPlatterLight(BRect(0, 0, 21, 21),
		false);
	light->SetExplicitSize(BSize(21, 21));
	fActivity = new BStringView("activity", "0.00 MB");
	fActivity->SetFont(be_bold_font);
	fSource = new BStringView("source", "");
	fSource->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.AddGroup(B_VERTICAL)
			.SetInsets(B_USE_WINDOW_INSETS)
			.AddGroup(B_HORIZONTAL)
				.Add(light)
				.Add(fActivity)
				.AddGlue()
				.Add(fSource)
			.End()
			.Add(fSetField)
			.Add(fSetLabel)
			.Add(fAmbience)
			.Add(fVolume)
			.Add(fThreshold)
			.Add(fAge)
		.End();

	// settings, with DiskClick's defaults
	fVolume->SetValue(settings.GetInt32("volume", 50));
	fThreshold->SetValue(settings.GetInt32("threshold", 20));
	fAge->SetValue(settings.GetInt32("age", 0));
	fAmbience->SetValue(settings.GetBool("ambience", true)
		? B_CONTROL_ON : B_CONTROL_OFF);
	BRect frame;
	if (settings.FindRect("frame", &frame) == B_OK) {
		MoveTo(frame.LeftTop());
		MoveOnScreen();
	} else
		CenterOnScreen();

	fEngine.SetVolume(Percent(fVolume));
	fEngine.SetThreshold(Percent(fThreshold));
	fEngine.SetDriveAge(fAge->Value() / 1000.0);
	fEngine.SetAmbience(fAmbience->Value() == B_CONTROL_ON);
	if (!fSoundsDir.empty()) {
		fEngine.SetBadSector(fSoundsDir + "/bad_sector.wav");
		fSets = pp::FindSoundSets(fSoundsDir);
	}
	_BuildSetMenu();

	std::string loop = settings.GetString("loop_set", "");
	std::string load = settings.GetString("load_set", "");
	if (loop.empty() && !fSets.empty())
		loop = load = fSets.front().path;
	if (!loop.empty())
		_UseSets(loop, load.empty() ? loop : load);
	_UpdateLabels();

	fHaveSound = fEngine.Start();
	if (!fHaveSound)
		fSource->SetText("No sound output");

#ifndef APP_COSMOE
	// a package upgrade takes the light out of the Deskbar: put it back
	// unless the user removed it
	if (_LightWanted() && !BDeskbar().HasItem(POWERPLATTER_LIGHT_NAME)) {
		entry_ref ref;
		app_info info;
		if (be_app->GetAppInfo(&info) == B_OK) {
			ref = info.ref;
#ifdef APP_VOS
			// glibc can't load a program as an add-on: V\OS gets a library
			BPath addOn(&info.ref);
			addOn.GetParent(&addOn);
			addOn.Append("../add-ons/PowerPlatter/PowerPlatterLight.so");
			get_ref_for_path(addOn.Path(), &ref);
#endif
			BDeskbar().AddItem(&ref);
		}
	}
	fLightItem->SetMarked(_LightWanted());
#endif
}


MainWindow::~MainWindow()
{
	delete fFolderPanel;
}


bool
MainWindow::QuitRequested()
{
	BMessage settings;
	SaveSettings(settings);
	StoreSettings(settings);
	return true;
}


void
MainWindow::SaveSettings(BMessage& settings)
{
	settings.AddInt32("volume", fVolume->Value());
	settings.AddInt32("threshold", fThreshold->Value());
	settings.AddInt32("age", fAge->Value());
	settings.AddBool("ambience", fAmbience->Value() == B_CONTROL_ON);
	settings.AddString("loop_set", fLoopPath.c_str());
	settings.AddString("load_set", fLoadPath.c_str());
	settings.AddRect("frame", Frame());
}


void
MainWindow::_BuildSetMenu()
{
	while (BMenuItem* item = fSetMenu->RemoveItem((int32)0))
		delete item;
	for (const pp::SoundSet& set : fSets) {
		BMessage* message = new BMessage(kMsgPickSet);
		message->AddString("path", set.path.c_str());
		fSetMenu->AddItem(new BMenuItem(set.name.c_str(), message));
	}
	if (fSets.empty())
		fSetMenu->AddItem(new BMenuItem("No sound sets found", NULL));
	fSetMenu->AddSeparatorItem();
	fSetMenu->AddItem(new BMenuItem("Other folder" B_UTF8_ELLIPSIS,
		new BMessage(kMsgOtherFolder)));
	fSetMenu->SetTargetForItems(this);
}


void
MainWindow::_UseSets(const std::string& loopPath, const std::string& loadPath)
{
	pp::SoundSet loopSet, loadSet;
	if (!pp::ReadSoundSet(loopPath, loopSet)
		|| !pp::ReadSoundSet(loadPath, loadSet)) {
		BString text;
		text.SetToFormat("There are no drive sounds in \"%s\". A sound set "
			"is a folder with looping.wav and load.wav files.",
			(loopPath == loadPath ? loopPath : loadPath).c_str());
		(new BAlert("PowerPlatter", text, "OK"))->Go(NULL);
		return;
	}
	std::string error;
	if (!fEngine.LoadSets(loopSet, loadSet, error)) {
		BString text;
		text.SetToFormat("The drive sounds couldn't be loaded: %s.",
			error.c_str());
		(new BAlert("PowerPlatter", text, "OK"))->Go(NULL);
		return;
	}
	fLoopPath = loopPath;
	fLoadPath = loadPath;

	_MarkCurrentSet();
}


void
MainWindow::_MarkCurrentSet()
{
	for (int32 i = 0; BMenuItem* item = fSetMenu->ItemAt(i); i++) {
		const char* path;
		item->SetMarked(fLoopPath == fLoadPath && item->Message() != NULL
			&& item->Message()->FindString("path", &path) == B_OK
			&& fLoopPath == path);
	}
	pp::SoundSet loopSet, loadSet;
	pp::ReadSoundSet(fLoopPath, loopSet);
	pp::ReadSoundSet(fLoadPath, loadSet);
	BString label;
	if (fLoopPath != fLoadPath) {
		fSetMenu->Superitem()->SetLabel("Randomized");
		label.SetToFormat("Hum: %s, seeks: %s", loopSet.name.c_str(),
			loadSet.name.c_str());
	} else if (fLoopPath.empty()) {
		fSetMenu->Superitem()->SetLabel("Choose a drive");
	} else if (fSetMenu->FindMarked() == NULL) {
		fSetMenu->Superitem()->SetLabel(loopSet.name.c_str());
		label = fLoopPath.c_str();
	}
	fSetLabel->SetText(label);
	// only a randomized or outside set needs the second line
	if (label.IsEmpty() != fSetLabel->IsHidden(fSetLabel)) {
		if (label.IsEmpty())
			fSetLabel->Hide();
		else
			fSetLabel->Show();
	}
}


void
MainWindow::_UpdateLabels()
{
	BString text;
	text.SetToFormat("Threshold: %.2f MB", Percent(fThreshold));
	fThreshold->SetLabel(text);
	if (fAge->Value() == 0)
		text = "Drive age: new (no bad sectors)";
	else
		text.SetToFormat("Drive age: %.1f%% bad sectors", fAge->Value() / 10.0);
	fAge->SetLabel(text);
	text.SetToFormat("Volume: %d%%", (int)fVolume->Value());
	fVolume->SetLabel(text);
}


bool
MainWindow::_LightWanted() const
{
	BPath marker;
	return LightMarkerPath(marker) == B_OK && BEntry(marker.Path()).Exists();
}


void
MainWindow::_ToggleDeskbarLight()
{
#ifndef APP_COSMOE
	BPath marker;
	if (LightMarkerPath(marker) != B_OK)
		return;
	BDeskbar deskbar;
	if (_LightWanted()) {
		BEntry(marker.Path()).Remove();
		deskbar.RemoveItem(POWERPLATTER_LIGHT_NAME);
	} else {
		BPath parent;
		marker.GetParent(&parent);
		create_directory(parent.Path(), 0755);
		BFile(marker.Path(), B_CREATE_FILE | B_WRITE_ONLY);
		app_info info;
		if (be_app->GetAppInfo(&info) == B_OK) {
			entry_ref ref = info.ref;
#ifdef APP_VOS
			BPath addOn(&info.ref);
			addOn.GetParent(&addOn);
			addOn.Append("../add-ons/PowerPlatter/PowerPlatterLight.so");
			get_ref_for_path(addOn.Path(), &ref);
#endif
			status_t status = deskbar.AddItem(&ref);
			if (status != B_OK) {
				BString text;
				text.SetToFormat("The light couldn't be added to the "
					"Deskbar: %s.", strerror(status));
				(new BAlert("PowerPlatter", text, "OK"))->Go(NULL);
			}
		}
	}
	fLightItem->SetMarked(_LightWanted());
#endif
}


void
MainWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgActivity:
		{
			double mb = message->GetDouble("mb", 0);
			BString text;
			text.SetToFormat("%.2f MB", mb);
			fActivity->SetText(text);
			if (fHaveSound)
				fSource->SetText(message->GetString("source", ""));
			break;
		}

		case kMsgPickSet:
		{
			const char* path;
			if (message->FindString("path", &path) == B_OK)
				_UseSets(path, path);
			break;
		}

		case kMsgRandomize:
		{
			// DiskClick's Randomize: one drive's hum, another drive's seeks
			if (fSets.size() < 2)
				break;
			size_t loop = rand() % fSets.size();
			size_t load = rand() % (fSets.size() - 1);
			if (load >= loop)
				load++;
			_UseSets(fSets[loop].path, fSets[load].path);
			break;
		}

		case kMsgOtherFolder:
		{
			if (fFolderPanel == NULL) {
				fFolderPanel = new BFilePanel(B_OPEN_PANEL,
					new BMessenger(this), NULL, B_DIRECTORY_NODE, false);
				fFolderPanel->Window()->SetTitle(
					"PowerPlatter: Choose a sound folder");
			}
			_MarkCurrentSet();	// the menu item itself isn't a drive
			fFolderPanel->Show();
			break;
		}

		case B_REFS_RECEIVED:
		{
			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK) {
				BPath path(&ref);
				_UseSets(path.Path(), path.Path());
			}
			break;
		}

		case kMsgAmbience:
			fEngine.SetAmbience(fAmbience->Value() == B_CONTROL_ON);
			break;

		case kMsgVolume:
			fEngine.SetVolume(Percent(fVolume));
			_UpdateLabels();
			break;

		case kMsgThreshold:
			fEngine.SetThreshold(Percent(fThreshold));
			_UpdateLabels();
			break;

		case kMsgAge:
			// DiskClick's 0.1 to 10 % per check, every 0.15 s while busy
			fEngine.SetDriveAge(fAge->Value() / 1000.0);
			_UpdateLabels();
			break;

		case kMsgToggleLight:
			_ToggleDeskbarLight();
			break;

		case B_ABOUT_REQUESTED:
		{
			BAboutWindow* about = new BAboutWindow("PowerPlatter",
				POWERPLATTER_SIGNATURE);
			const char* authors[] = {"Ian Dumych", NULL};
			about->AddCopyright(2026, "Ian Dumych");
			about->AddAuthors(authors);
			about->AddDescription("The sound of an old hard disk, played "
				"from your disks' real activity.");
			about->AddExtraInfo("A port of DiskClick by Deervo "
				"(deervo.itch.io/diskclick), with its drive recordings. "
				"MIT licence. Not affiliated with or endorsed by Deervo.");
			about->Show();
			break;
		}

		default:
			BWindow::MessageReceived(message);
	}
}
