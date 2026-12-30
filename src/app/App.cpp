// Copyright 2026, Ian Dumych. MIT licence.
// PowerPlatter: the sound of an old hard disk, from the disks' real
// activity. A port of DiskClick by Deervo.
#include "DiskLight.h"
#include "MainWindow.h"
#include "Settings.h"

#include <Application.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Path.h>
#include <String.h>

#include <stdio.h>


static status_t
SettingsPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status == B_OK)
		status = path.Append("PowerPlatter/settings");
	return status;
}


BMessage
LoadSettings()
{
	BMessage settings;
	BPath path;
	BFile file;
	if (SettingsPath(path) == B_OK
		&& file.SetTo(path.Path(), B_READ_ONLY) == B_OK)
		settings.Unflatten(&file);
	return settings;
}


void
StoreSettings(const BMessage& settings)
{
	BPath path, parent;
	if (SettingsPath(path) != B_OK || path.GetParent(&parent) != B_OK)
		return;
	create_directory(parent.Path(), 0755);
	// write a new file and move it over the old one: a crash halfway
	// leaves the old settings
	BString temporary(path.Path());
	temporary << ".new";
	BFile file(temporary.String(), B_CREATE_FILE | B_ERASE_FILE | B_WRITE_ONLY);
	if (file.InitCheck() == B_OK && settings.Flatten(&file) == B_OK
		&& file.Sync() == B_OK)
		rename(temporary.String(), path.Path());
}


class App : public BApplication {
public:
	App()
		:
		BApplication(POWERPLATTER_SIGNATURE)
	{
	}

	virtual void ReadyToRun()
	{
		(new MainWindow(LoadSettings()))->Show();
	}
};


int
main()
{
	App app;
	app.Run();
	return 0;
}
