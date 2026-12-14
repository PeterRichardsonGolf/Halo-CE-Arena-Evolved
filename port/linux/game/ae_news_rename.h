/*
AE_NEWS_RENAME.H

Included by community.c before Content Evolved's news block: its public community_news_* become ce_news_*, so that
ae_news.c answers community_news_* for the section the NEWS window shows.
*/

#ifndef __AE_NEWS_RENAME_H
#define __AE_NEWS_RENAME_H

#define community_news_count ce_news_count
#define community_news_name ce_news_name
#define community_news_date ce_news_date
#define community_news_build ce_news_build
#define community_news_text ce_news_text
#define community_news_latest_build ce_news_latest_build

#endif
