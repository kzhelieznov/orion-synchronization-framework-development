//------------------------------------------------------------
// Name: Helpers.mm
//
// Description: Implemenation of platform iOS helpers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#if TARGET_OS_IOS
#include "Platform/iOS/Helpers.h"
#include <UIKit/UIKit.h>

namespace Hexagon::Orion::Platform::Helpers
{

void OpenURL(const char *url)
{
	if (url == nullptr) return;
	NSString *nsUrl = [NSString stringWithUTF8String:url];
	NSURL *nsurl = [NSURL URLWithString:nsUrl];
	if (nsurl && [[UIApplication sharedApplication] canOpenURL:nsurl]) {
	    dispatch_async(dispatch_get_main_queue(), ^{
		[[UIApplication sharedApplication] openURL:nsurl options:@{} completionHandler:nil];
	    });
	}
}

}
#endif //TARGET_OS_IOS
