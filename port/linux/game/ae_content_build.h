/*
AE_CONTENT_BUILD.H

The Content Evolved build this tree's classic menus and services follow (the main menu's BUILD tag, the build the
community server is told). AE's CI numbers no build, so HALO_BUILD_NUMBER is 0 there and the menu showed "BUILD DEV";
the constant is set with each merge of his release.
*/

#ifndef __AE_CONTENT_BUILD_H
#define __AE_CONTENT_BUILD_H

#define AE_CONTENT_EVOLVED_BUILD 154

/* the build number to show and send: a number CI gave the build, else the Content Evolved build merged */
static inline long ae_content_build_number(long ci_number)
{
	return ci_number > 0 ? ci_number : AE_CONTENT_EVOLVED_BUILD;
}

#endif
