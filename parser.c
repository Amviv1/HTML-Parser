#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Element.h"
#include "Buffer.h"

const char HTML_HEADER[] = "!DOCTYPE";
const char HTML_COMMENT_START[] = "<!--";
const char HTML_COMMENT_END[] = "-->";

const char *inline_elems[19] = {
    "area",
    "base",
    "basefont",
    "bgsound",
    "br",
    "col",
    "embed",
    "hr",
    "img",
    "isindex",
    "keygen",
    "meta",
    "param",
    "circle",
    "track",
    "spacer",
    "wbr",
    "input",
    "link"
};

//tags where next tag of same type implies the closing of the previous one
const char *may_skip_end[5] = {
    "li",
    "td",
    "tr",
    "option",
    "optgroup"
};

//skip until end tag and just copy into *data
const char *special_elems[3] = {
    "style",
    "script",
    "svg"
};

typedef enum ElementType {
    _normal,
    _inline,
    _special,
    _mayskip
} ElementType;

char* read_file(const char *fname){
    FILE *f = fopen(fname, "r");

    if (f == NULL) {
        printf("Error opening file\n");
        exit(1);
    }

    fseek(f, (long) 0, SEEK_END);
    size_t size = ftell(f);
    fseek(f, (long) 0, SEEK_SET);

    char *data = malloc(sizeof(char) * (size + 1));

    size_t i = 0;
    char c = fgetc(f);

    while (c != EOF){
        data[i++] = c;
        c = fgetc(f);
    }

    data[i] = '\0';

    return data;
}

void print_html(Element *root){
    printf("<%s>\n", root->name);
    for (int i = 0; i < root->num_children; i++){
        print_html(root->children[i]);
    }
    printf("</%s>\n", root->name);
}

void read_attrs(CharBuffer *buff, Element *elem){
    CharWriter *attr_key = create_char_writer(512); //setting keys and values to 512 bytes each (realistically how long would they be?)
    CharWriter *attr_value = create_char_writer(512); //update: apparantly rlly long ;( switched to CharWriter..
    char c = next_char(buff);
    int i;

    while (c != '\0'){
        i = 0;

        skip_chars(buff, ' ');
        c = next_char(buff);
    
        //check for end of element
        if (c == '/' || c == '>'){
            return;
        }
    
        while (c != '=' && c != ' ' && c != '>'){
            write_char(attr_key, get_char(buff));
            c = next_char(buff);
        }
    
        skip_chars(buff, ' ');
        c = next_char(buff);

        if (c != '='){
            Attribute *attr = create_attr(attr_key->data, "");
            add_attr(elem, attr);
            rewind_writer(attr_key, 0);
            continue;
        }

        if (c == '/' || c == '>'){
            return;
        }
        
        //discard equals sign in buffer
        get_char(buff);
        c = next_char(buff);
        i = 0;

        skip_chars(buff, ' ');
        c = next_char(buff);
        char d;

        //attributs may be passed without quotations 
        if (c == '"' || c == '\''){
            //gets the quote used
            d = get_char(buff);
            c = next_char(buff);
        } else {
            d = ' ';
        }
    
        //loop until next quote/space
        while (c != d && c != '>'){ 
            write_char(attr_value, get_char(buff));
            c = next_char(buff);
        }
    
        //discard quote if its there
        if (c == d){
            get_char(buff);
        }
        
        Attribute *attr = create_attr(attr_key->data, attr_value->data);
        rewind_writer(attr_key, 0);
        rewind_writer(attr_value, 0);
        add_attr(elem, attr);
    }

    free_char_writer(attr_key);
    free_char_writer(attr_value);

}

void skip_special(CharBuffer *buff, Element *elem){
    if (get_char(buff) != '>') {
        printf("error proccessing in function skip_special\n");
        exit(1);
    }

    char out_tag[strlen(elem->name) + 3];

    sprintf(out_tag, "%s%s", "</", elem->name);

    int len = strlen(out_tag);
    char c = next_char(buff);

    while (c != '\0'){

        if (c == '<'){
            if (strncmp(out_tag, get_str(buff), len) == 0){
                buff->i += len;
                skip_chars(buff, ' ');
                return;
            }
        }

        write_char(elem->data, get_char(buff));
        c = next_char(buff);
        
    }

}

ElementType elem_type(char *name){
    char filtered_name[512];
    int f = 0;

    for (int i = 0; i < strlen(name); i++){
        if (name[i] != '/'){
            filtered_name[f++] = name[i];
        }
    }

    filtered_name[f] = '\0';

    for (int i = 1; i < 19; i++){
        if (strcmp(inline_elems[i], filtered_name) == 0){
            return _inline;
        }
    }

    for (int i = 0; i < 3; i++){
        if (strcmp(special_elems[i], filtered_name) == 0){
            return _special;
        }
    }

    for (int i = 0; i < 5; i++){
        if (strcmp(may_skip_end[i], filtered_name) == 0){
            return _mayskip;
        }
    }

    return _normal;
}

Element* read_elem(CharBuffer *buff, Element *parent){

    if (prev_char(buff) != '<') {
        printf("Something went wrong while parsing ;(\n");
        exit(1);
    }

    char c = next_char(buff);
    char tmp[512]; //setting name buffer size to 512 bytes
    int i = 0;

    //end of element block
    if (c == '/'){
        get_char(buff);

        Element *ret = parent->parent;

        //weird behaviour where closing tag for a _mayskip is implied if its parent closes (like </ul> would end a open <li>)
        if (elem_type(parent->name) == _mayskip && strncmp(parent->name, get_str(buff), strlen(parent->name)) != 0){
            ret = ret->parent;
        }

        while (next_char(buff) != '>'){ 
            get_char(buff); 
        }

        return ret;
    }

    //comments
    if (strncmp(get_str(buff), &HTML_COMMENT_START[1], strlen(HTML_COMMENT_START) - 1) == 0){
        //skip !--
        buff->i += 3;
        
        Element *elem = create_elem("comment", parent);
        add_child(parent, elem);

        while (strncmp(get_str(buff), HTML_COMMENT_END, strlen(HTML_COMMENT_END)) != 0){
            write_char(elem->data, get_char(buff));
        }

        //skip the dashes when the comment end equals
        buff->i += 2;

        return parent;
    }

    while (c != '>' && c != ' ' && c != '/'){
        tmp[i++] = get_char(buff);
        c = next_char(buff);
    }

    tmp[i] = '\0';

    char *name = tmp;
    ElementType t = elem_type(name);

    skip_chars(buff, ' ');
    c = next_char(buff);

    // special case where next <tag> tag implies the closing of a previous one, the end tag may or may not be ommitted
    if (t == _mayskip && strcasecmp(name, parent->name) == 0){
        //close the previous tag
        Element *elem = create_elem(name, parent->parent);
        read_attrs(buff, elem);
        add_child(parent->parent, elem);

        return elem;
    }

    //check if name matches inline elems or ends with a /

    Element *elem = create_elem(name, parent);
    read_attrs(buff, elem);
    add_child(parent, elem);

    if (t == _inline || next_char(buff) == '/'){

        if (next_char(buff) == '/') {
            get_char(buff);
        }

        return parent;

    } else if (t == _special){

        skip_special(buff, elem);

        return parent;

    } else if (strcasecmp(name, HTML_HEADER) == 0){
        return parent;
    }

    return elem;
}

Element* parse_data(const char *data){
    Element *root = create_elem("root", NULL);
    CharBuffer buff = {
        .data = data,
        .i = 0
    };

    Element *parent = root;

    char c = get_char(&buff);

    while (c != '\0'){

        if (c == '<'){
            parent = read_elem(&buff, parent);

            if (get_char(&buff) != '>') {
                printf("Error parsing data\n");
                exit(1);
            }

        } else{
            if (c != '\n' && c != '\t' && c != ' '){
                write_char(parent->data, c);
            }

        }

        c = get_char(&buff);
    }

    return root;
}

ElementList* query_child_attr(Element *root, Attribute *attr){
    ElementList *el = create_elem_list();

    for (int i = 0; i < root->num_children; i++){
        Element *elem = root->children[i];
        for (int a = 0; a < elem->attr->size; a++){
            Attribute *current_attr = elem->attr->attributes[a];
            if (attr_equal(attr, current_attr)){
                add_elem(el, elem);
                break;
            }
        }
        
    }

    return el;
}

ElementList* query_child_key(Element *root, char *key){
    ElementList *el = create_elem_list();

    for (int i = 0; i < root->num_children; i++){
        Element *elem = root->children[i];
        for (int a = 0; a < elem->attr->size; a++){
            Attribute *current_attr = elem->attr->attributes[a];
            if (strcmp(key, current_attr->key) == 0){
                add_elem(el, elem);
                break;
            }
        }
        
    }

    return el;
}

ElementList* query_child_name(Element *root, char *name){
    ElementList *el = create_elem_list();

    for (int i = 0; i < root->num_children; i++){
        Element *elem = root->children[i];
        if (strcmp(elem->name, name) == 0){
            add_elem(el, elem);
        }
    }

    return el;
}

ElementList* query_tree_attr(Element *root, Attribute *attr){
    ElementList *el = query_child_attr(root, attr);

    for (int i = 0; i < root->num_children; i++){
        Element *child = root->children[i];
        ElementList *sub_list = query_tree_attr(child, attr);
        for (int j = 0; j < sub_list->size; j++){
            add_elem(el, sub_list->elems[j]);
        }
    }

    return el;
}

ElementList* query_tree_key(Element *root, char *key){
    ElementList *el = query_child_key(root, key);

    for (int i = 0; i < root->num_children; i++){
        Element *child = root->children[i];
        ElementList *sub_list = query_tree_key(child, key);
        for (int j = 0; j < sub_list->size; j++){
            add_elem(el, sub_list->elems[j]);
        }
    }

    return el;
}

ElementList* query_tree_name(Element *root, char *name){
    ElementList *el = query_child_name(root, name);

    for (int i = 0; i < root->num_children; i++){
        Element *child = root->children[i];
        ElementList *sub_list = query_tree_name(child, name);
        for (int j = 0; j < sub_list->size; j++){
            add_elem(el, sub_list->elems[j]);
        }
    }

    return el;
}

typedef struct Entity {
    char *code;
    char symbol;
} Entity;

//common entities
Entity html_entity_codes[7] = {
    {"&#34", '"'},
    {"&quot;", '"'},
    {"&#37", '%'},
    {"&amp;", '&'},
    {"&#38;", '&'},
    {"&#39;", '\''},
    {"&apos;", '\''}
};

char* convert_html_entities(char *link){ //all nonempty strings that start with '&' and end with ';' must be html entities
    CharWriter w = {
        .size = strlen(link),
        .i = 0,
        .data = malloc(strlen(link)),
    };

    for (int c = 0; c < strlen(link); c++){
        if (link[c] == '&'){

            int e;
        
            for (e = 0; e < 7; e++){
                Entity ent = html_entity_codes[e];
                if (strncmp(&link[c], ent.code, strlen(ent.code)) == 0){
                    write_char(&w, ent.symbol);
                    c += strlen(ent.code) - 1;
                    break;
                }
            }

        } else {
            write_char(&w, link[c]);
        }

    }

    return w.data; 
}

// int main(){
//     return 0;
// }
