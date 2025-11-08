#pragma once
#include <string.h>

typedef struct Attribute {
    char *key;
    char *value;
} Attribute;

typedef struct AttributeList {
    int size;
    Attribute **attributes;
} AttributeList;

typedef struct CharWriter {
    char *data;
    size_t i;
    size_t size;
} CharWriter;

typedef struct CharBuffer {
    const char *data;
    size_t i;
} CharBuffer;

typedef struct Element {
    char *name;
    CharWriter *data;
    int num_children;
    AttributeList *attr;
    struct Element *parent;
    struct Element **children;
} Element;

typedef struct ElementList {
    int size;
    Element **elems;
} ElementList;

