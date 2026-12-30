// Copyright 2026, Ian Dumych. MIT licence.
#pragma once

#include "Engine.h"
#include "SoundSets.h"

#include <Window.h>

#include <string>
#include <vector>

class BCheckBox;
class BFilePanel;
class BMenuField;
class BMenuItem;
class BPopUpMenu;
class BSlider;
class BStringView;

class MainWindow : public BWindow {
public:
							MainWindow(const BMessage& settings);
	virtual					~MainWindow();

	virtual bool			QuitRequested();
	virtual void			MessageReceived(BMessage* message);

	void					SaveSettings(BMessage& settings);

private:
	void					_BuildSetMenu();
	void					_UseSets(const std::string& loopPath,
								const std::string& loadPath);
	void					_UpdateLabels();
	void					_MarkCurrentSet();
	void					_ToggleDeskbarLight();
	bool					_LightWanted() const;

	Engine					fEngine;
	std::string				fSoundsDir;
	std::vector<pp::SoundSet> fSets;
	std::string				fLoopPath;	// the set the ambience comes from
	std::string				fLoadPath;	// the set the load sounds come from

	BPopUpMenu*				fSetMenu;
	BMenuField*				fSetField;
	BStringView*			fSetLabel;
	BCheckBox*				fAmbience;
	BSlider*				fVolume;
	BSlider*				fThreshold;
	BSlider*				fAge;
	BStringView*			fActivity;
	BStringView*			fSource;
	BMenuItem*				fLightItem = NULL;
	BFilePanel*				fFolderPanel = NULL;
	bool					fHaveSound;
};
