// Copyright 2026, Ian Dumych. MIT licence.
// A hard disk light: lit while the disks read or write. It watches the
// disks itself, so the one in the Deskbar works while the app is closed.
#pragma once

#include "DiskCounter.h"

#include <View.h>

class BMessageRunner;
class BPath;

#define POWERPLATTER_SIGNATURE "application/x-vnd.idumych-PowerPlatter"
#define POWERPLATTER_LIGHT_NAME "PowerPlatterLight"

class PowerPlatterLight : public BView {
public:
							PowerPlatterLight(BRect frame, bool inDeskbar);
							PowerPlatterLight(BMessage* archive);
	virtual					~PowerPlatterLight();

	static BArchivable*		Instantiate(BMessage* archive);
	virtual status_t		Archive(BMessage* archive, bool deep = true) const;

	virtual void			AttachedToWindow();
	virtual void			DetachedFromWindow();
	virtual void			Draw(BRect updateRect);
	virtual void			MessageReceived(BMessage* message);
	virtual void			MouseDown(BPoint where);

private:
	void					_Poll();

	DiskCounter				fCounter;
	BMessageRunner*			fRunner = NULL;
	uint64					fLast = 0;
	bool					fHaveLast = false;
	int						fLit = 0;	// polls left to stay lit
	bool					fInDeskbar;
};

// the marker file that says the user wants the light in the Deskbar
status_t LightMarkerPath(BPath& path);
