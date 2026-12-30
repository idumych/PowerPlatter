// Copyright 2026, Ian Dumych. MIT licence.
#include "DiskLight.h"

#include <Alert.h>
#ifndef APP_COSMOE
#	include <Deskbar.h>
#endif
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Window.h>

#include <algorithm>

static const uint32 kMsgPoll = 'poll';
static const uint32 kMsgOpenApp = 'open';
static const uint32 kMsgRemove = 'rmov';
static const bigtime_t kPollInterval = 100000;
// a single short access still shows as a blink
static const int kLitPolls = 2;


status_t
LightMarkerPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status == B_OK)
		status = path.Append("PowerPlatter/deskbar_light");
	return status;
}


PowerPlatterLight::PowerPlatterLight(BRect frame, bool inDeskbar)
	:
	BView(frame, POWERPLATTER_LIGHT_NAME, B_FOLLOW_NONE, B_WILL_DRAW),
	fInDeskbar(inDeskbar)
{
}


PowerPlatterLight::PowerPlatterLight(BMessage* archive)
	:
	BView(archive),
	fInDeskbar(true)
{
}


PowerPlatterLight::~PowerPlatterLight()
{
	delete fRunner;
}


BArchivable*
PowerPlatterLight::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, "PowerPlatterLight"))
		return NULL;
	return new PowerPlatterLight(archive);
}


status_t
PowerPlatterLight::Archive(BMessage* archive, bool deep) const
{
	status_t status = BView::Archive(archive, deep);
#ifndef APP_VOS
	// Renku: the app itself is the add-on. V\OS loads PowerPlatterLight.so,
	// which stays loaded, and can't load the app (a PIE) as a library.
	if (status == B_OK)
		status = archive->AddString("add_on", POWERPLATTER_SIGNATURE);
#endif
	if (status == B_OK)
		status = archive->AddString("class", "PowerPlatterLight");
	return status;
}


void
PowerPlatterLight::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (Parent() != NULL)
		AdoptParentColors();
	else
		AdoptSystemColors();
	SetToolTip("Hard disk light");
	BMessage poll(kMsgPoll);
	fRunner = new BMessageRunner(BMessenger(this), &poll, kPollInterval);
}


void
PowerPlatterLight::DetachedFromWindow()
{
	delete fRunner;
	fRunner = NULL;
	BView::DetachedFromWindow();
}


void
PowerPlatterLight::_Poll()
{
	uint64_t bytes;
	if (!fCounter.Read(bytes))
		return;
	const bool moved = fHaveLast && bytes > fLast;
	fLast = bytes;
	fHaveLast = true;

	const bool wasLit = fLit > 0;
	if (moved)
		fLit = kLitPolls;
	else if (fLit > 0)
		fLit--;
	if (wasLit != (fLit > 0))
		Invalidate();
}


void
PowerPlatterLight::Draw(BRect)
{
	BRect bounds = Bounds();
	float size = std::min(bounds.Width(), bounds.Height()) - 4;
	if (size < 4)
		size = std::min(bounds.Width(), bounds.Height());
	BPoint center((bounds.left + bounds.right) / 2,
		(bounds.top + bounds.bottom) / 2);
	float radius = size / 2;

	const bool lit = fLit > 0;
	SetDrawingMode(B_OP_ALPHA);
	// the bezel
	SetHighColor(40, 40, 40, 255);
	FillEllipse(center, radius + 1, radius + 1);
	// the lamp: amber when the disk works, dark when it rests
	if (lit)
		SetHighColor(255, 150, 20, 255);
	else
		SetHighColor(90, 50, 15, 255);
	FillEllipse(center, radius, radius);
	// a highlight, so it reads as a lamp at 16 pixels
	SetHighColor(255, 255, 255, lit ? 170 : 60);
	FillEllipse(BPoint(center.x - radius / 3, center.y - radius / 3),
		radius / 3, radius / 3);
	SetDrawingMode(B_OP_COPY);
}


void
PowerPlatterLight::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPoll:
			_Poll();
			break;

		case kMsgOpenApp:
			be_roster->Launch(POWERPLATTER_SIGNATURE);
			break;

		case kMsgRemove:
		{
			BPath marker;
			if (LightMarkerPath(marker) == B_OK)
				BEntry(marker.Path()).Remove();
#ifndef APP_COSMOE
			BDeskbar().RemoveItem(POWERPLATTER_LIGHT_NAME);
#endif
			break;
		}

		default:
			BView::MessageReceived(message);
	}
}


void
PowerPlatterLight::MouseDown(BPoint where)
{
	if (!fInDeskbar)
		return;
	BPopUpMenu* menu = new BPopUpMenu("light", false, false);
	menu->AddItem(new BMenuItem("Open PowerPlatter",
		new BMessage(kMsgOpenApp)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Remove from Deskbar",
		new BMessage(kMsgRemove)));
	menu->SetTargetForItems(this);
	ConvertToScreen(&where);
	menu->Go(where, true, true, true);
}


#ifndef APP_COSMOE
extern "C" _EXPORT BView*
instantiate_deskbar_item(float maxWidth, float maxHeight)
{
	float size = std::min(maxWidth, maxHeight);
	return new PowerPlatterLight(BRect(0, 0, size - 1, size - 1), true);
}
#endif
