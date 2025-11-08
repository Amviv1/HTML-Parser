#include <stdlib.h>
#include <stdio.h>
#include "Element.h"

char next_char(CharBuffer *buff){
    return buff->data[buff->i];
}

char get_char(CharBuffer *buff){
    return buff->data[buff->i++];
}

const char* get_str(CharBuffer *buff){
    return &buff->data[buff->i];
}

char prev_char(CharBuffer *buff){
    return buff->data[buff->i - 1];
}

void skip_chars(CharBuffer *buff, char c){
    while (next_char(buff) == c){
        buff->i++;
    }
}

void write_char(CharWriter *w, char c){
    if (w->i + 1 > w->size - 2){
        w->data = realloc(w->data, sizeof(char) * w->size * 2 + 1);
        w->size *= 2;
    }
    w->data[w->i++] = c;
    w->data[w->i] = '\0';
}

//push back writer to start writing from a previous index
void rewind_writer(CharWriter *w, size_t idx){
    w->data[idx] = '\0';
    w->i = idx;
}

CharWriter* create_char_writer(size_t data_size){
    CharWriter *w = malloc(sizeof(CharWriter));

    w->size = data_size;
    w->i = 0;
    w->data = malloc(sizeof(char) * data_size);
    w->data[0] = '\0';

    return w;
}

//creates empty AttributeList
AttributeList* create_attr_list(){
    AttributeList *al = malloc(sizeof(AttributeList));
    al->size = 0;

    return al;
}

Attribute* create_attr(char *key, char *value){
    Attribute *attr = malloc(sizeof(Attribute));
    attr->key = malloc(sizeof(char) * strlen(key) + 1);
    attr->value = malloc(sizeof(char) * strlen(value) + 1);

    memcpy(attr->key, key, strlen(key) + 1);
    memcpy(attr->value, value, strlen(value) + 1);

    return attr;
}

Attribute* get_attr(AttributeList *attrs, char *key){

    for (int i = 0; i < attrs->size; i++){
        Attribute *attr = attrs->attributes[i];
        if (strcmp(attr->key, key) == 0){
            return attr;
        }
    }

    return NULL;
}

ElementList* create_elem_list(){
    ElementList *el = malloc(sizeof(ElementList));
    el->elems = malloc(sizeof(Element*));
    el->elems[0] = NULL;
    el->size = 0;

    return el;
}

Element* create_elem(char *name, Element *parent){
    Element *elem = malloc(sizeof(Element));
    elem->parent = parent;
    elem->name = malloc(sizeof(char) * strlen(name) + 1); 
    elem->attr = create_attr_list();
    elem->data = create_char_writer(256);
    elem->children = malloc(sizeof(Element*) * 2);
    elem->num_children = 0;

    memcpy(elem->name, name, strlen(name) * sizeof(char));

    return elem;
}

int attr_equal(Attribute *A, Attribute *B){
    return (strcmp(A->key, B->key) == 0) && (strcmp(A->value, B->value) == 0);
}

void free_attr(Attribute *attr){
    free(attr->key);
    free(attr->value);
    free(attr);
}

void free_attr_list(AttributeList *attr_list){
    for (int i = 0; i < attr_list->size; i++){
        free_attr(attr_list->attributes[i]);
    }
    free(attr_list->attributes);
    free(attr_list);
}

void free_char_writer(CharWriter *w){
    free(w->data);
    free(w);
}

void free_elem_list(ElementList *el){
    free(el->elems);
    free(el);
}

void free_elem(Element *elem){
    free_attr_list(elem->attr);
    free_char_writer(elem->data);

    for (int i = 0; i < elem->num_children; i++){
        free_elem(elem->children[i]);
    }

    free(elem->children);
    free(elem->name);
    free(elem);
}

void add_attr(Element *elem, Attribute *attr){
    AttributeList *list = elem->attr;
    list->attributes = realloc(list->attributes, sizeof(Attribute*) * (list->size + 1));
    list->attributes[list->size++] = attr;
}

void add_elem(ElementList *elem_list, Element *elem){
    elem_list->elems = realloc(elem_list->elems, (elem_list->size + 1) * sizeof(Element*));
    elem_list->elems[elem_list->size++] = elem;
}

void add_child(Element *parent, Element *child){
    parent->children = realloc(parent->children, sizeof(Element*) * (parent->num_children + 1));
    parent->children[parent->num_children++] = child;
}

void print_elem(Element *elem){
    printf("---------------------------------\n");
    printf("Name: %s, %d children\n Data: %s\n", elem->name, elem->num_children, elem->data->data);

    for (int i = 0; i < elem->num_children; i++){
        printf("child[%d]: %s\n", i, elem->children[i]->name);
    }

    printf("attributes: \n");

    for (int i = 0; i < elem->attr->size; i++){
        printf("%s = %s\n", elem->attr->attributes[i]->key,  elem->attr->attributes[i]->value);
    }

    printf("---------------------------------\n");
}