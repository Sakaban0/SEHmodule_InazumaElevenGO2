#pragma once
#include <stddef.h>
#include <stdbool.h>
bool isJapanese(void);
typedef struct {const char *key,*fallback; char local[144];} Label;
void languageInit(void);
const char *tr(const char *key);
typedef void (*NameLoader)(const char *key,const char *value);
void loadGameLabels(const char *module,Label *entries,size_t count,NameLoader loadName);
