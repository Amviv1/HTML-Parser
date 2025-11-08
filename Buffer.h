#pragma once
#include "Element.h"

char next_char(CharBuffer *buff);

char get_char(CharBuffer *buff);

const char* get_str(CharBuffer *buff);

char prev_char(CharBuffer *buff);

void skip_chars(CharBuffer *buff, char c);

void write_char(CharWriter *w, char c);

CharWriter* create_char_writer(size_t data_size);

AttributeList* create_attr_list();

Attribute* create_attr(char *key, char *value);

Attribute* get_attr(AttributeList *attrs, char *key);

Element* create_elem(char *name, Element *parent);

ElementList* create_elem_list();

void free_attr(Attribute *attr);

void free_attr_list(AttributeList *attr_list);

void free_char_writer(CharWriter *w);

void free_elem(Element *elem);

void free_elem_list(ElementList *el);

void add_attr(Element *elem, Attribute *attr);

void add_child(Element *parent, Element *child);

void print_elem(Element *elem);

void add_elem(ElementList *elem_list, Element *elem);

void rewind_writer(CharWriter *w, size_t idx);

int attr_equal(Attribute *A, Attribute *B);