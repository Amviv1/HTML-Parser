#pragma once
#include "Element.h"
#include "Buffer.h"

char* read_file(const char *fname);

Element* parse_data(const char *data);

ElementList* query_child_attr(Element *root, Attribute *attr);

ElementList* query_tree_attr(Element *root, Attribute *attr);

ElementList* query_child_name(Element *root, char *name);

ElementList* query_child_key(Element *root, char *tag);

ElementList* query_tree_key(Element *root, char *tag);

ElementList* query_tree_name(Element *root, char *name);

char* convert_html_entities(char *link);

void print_html(Element *root);

//(Element*, Attribute*)->Element* retruns first element that matches the attribute or NULL if none exist
#define find_attr(_root, _attr) query_tree_attr(_root, _attr)->elems[0]

//(Element*, char*)->Element* retruns first element that has the tag/key in its attributes or NULL if none exist
#define find_key(_root, _tag) query_tree_key(_root, _tag)->elems[0]

//(Element*, char*)->Element* retruns first element that has the name or NULL if none exist
#define find_name(_root, _name) query_tree_name(_root, _name)->elems[0]