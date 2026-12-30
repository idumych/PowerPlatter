// Copyright 2026, Ian Dumych. MIT licence.
// The app's settings, a flattened BMessage in the user's settings folder.
#pragma once

#include <Message.h>

BMessage LoadSettings();
void StoreSettings(const BMessage& settings);
