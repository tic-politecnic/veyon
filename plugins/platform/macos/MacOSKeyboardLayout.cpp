// SPDX-FileCopyrightText: 2026 Jaume Ferrando
// SPDX-License-Identifier: GPL-2.0-or-later

// don't let AssertMacros.h (included by Carbon) define check(), verify() etc.
#define __ASSERT_MACROS_DEFINE_VERSIONS_WITHOUT_UNDERSCORES 0

#include <Carbon/Carbon.h>

#include "MacOSKeyboardLayout.h"


QString MacOSKeyboardLayout::currentLayoutId()
{
	QString layoutId;

	const auto inputSource = TISCopyCurrentKeyboardLayoutInputSource();
	if (inputSource)
	{
		const auto sourceId = static_cast<CFStringRef>(TISGetInputSourceProperty(inputSource, kTISPropertyInputSourceID));
		if (sourceId)
		{
			layoutId = QString::fromCFString(sourceId);
		}
		CFRelease(inputSource);
	}

	return layoutId;
}



bool MacOSKeyboardLayout::selectLayout(const QString& layoutId)
{
	if (layoutId.isEmpty())
	{
		return false;
	}

	const auto layoutIdRef = layoutId.toCFString();
	const void* keys[] = { kTISPropertyInputSourceID };
	const void* values[] = { layoutIdRef };
	const auto filter = CFDictionaryCreate(kCFAllocatorDefault, keys, values, 1,
										   &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	const auto sources = TISCreateInputSourceList(filter, true);

	bool success = false;
	if (sources)
	{
		if (CFArrayGetCount(sources) > 0)
		{
			const auto source = static_cast<TISInputSourceRef>(const_cast<void*>(CFArrayGetValueAtIndex(sources, 0)));
			TISEnableInputSource(source);
			success = TISSelectInputSource(source) == noErr;
		}
		CFRelease(sources);
	}

	CFRelease(filter);
	CFRelease(layoutIdRef);

	return success;
}
