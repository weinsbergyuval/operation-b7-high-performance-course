#include "messages.h"
#include <stdlib.h> // calloc, malloc, realloc, free
#include <stdint.h> // SIZE_MAX  
#include <string.h>

int store_init(MessageStore *store, size_t initial_capacity)
{
    if (store == NULL) return 0;
    store->messages = NULL;
    store->count = 0;
    store->capacity = 0;
    
    if (initial_capacity == 0) return 1;
    if (initial_capacity > SIZE_MAX / sizeof(Message)) return 0; //we want to check that capacity * msg > max
    
    Message *arr = calloc(initial_capacity, sizeof(Message));
    if(arr == NULL) return 0; //calloc failed and returned NULL

    store->messages = arr;
    store->capacity = initial_capacity;

   return 1;
}

int message_init(Message *msg, int id, const char *text)
{
    if (msg == NULL) return 0;
    msg->id = 0;
    msg->text = NULL;

    if (text == NULL || id <= 0) return 0;
    size_t len = strlen(text);
    char *copy = malloc(len +1); // +1 for \0
    if (copy == NULL) return 0;
    strcpy(copy, text);
    msg->text = copy;
    msg->id = id;

    return 1;
}

int store_reserve(Message **messages, size_t *capacity, size_t required)
{
    if (messages == NULL || capacity == NULL) return 0;
    if (required <= *capacity) return 1; //enough space

    //new capacity
    size_t new_cap = (*capacity == 0) ? 4 : *capacity;
    while (new_cap < required){
        if (new_cap > SIZE_MAX / 2){
            new_cap = required; //doubling it will cause overflow
            break;
        }
        new_cap *= 2;
    }
    if (new_cap > SIZE_MAX / sizeof(Message)) return 0; //will overflow

    Message *tmp = realloc(*messages, new_cap * sizeof(Message));
    if (tmp == NULL) return 0;

    for (size_t i = *capacity; i < new_cap; i++) {
        tmp[i].id = 0;
        tmp[i].text = NULL;
    }
    *messages = tmp;
    *capacity = new_cap;
    return 1;
}

int store_append(MessageStore *store, int id, const char *text)
{
    if (store == NULL) return 0;
    if (store->count == SIZE_MAX) return 0; // count+1 would overflow

    // make room for one more message
    if (!store_reserve(&store->messages, &store->capacity, store->count + 1)) return 0;

    // build the message in the next free slot
    if (!message_init(&store->messages[store->count], id, text)) return 0;

    store->count++; // only after everything worked
    return 1;
}

void message_free(Message *msg)
{
    if (msg == NULL) return;
    free(msg->text);
    msg->text = NULL;
    msg->id = 0;
}

void store_free(MessageStore *store)
{
    if (store == NULL) return;
    for (size_t i = 0; i < store->count; i++) {
        message_free(&store->messages[i]);
    }
    free(store->messages);
    store->messages = NULL;
    store->count = 0;
    store->capacity = 0;
}


int store_clone(MessageStore *dest, const MessageStore *source)
{
    if (dest == NULL || source == NULL) return 0;
    if (source->count > 0 && source->messages == NULL) return 0; // broken source

    // new array with room for every message (dest stays empty if this fails)
    if (!store_init(dest, source->count)) return 0;

    // copy each message - store_append makes a new copy of the text
    for (size_t i = 0; i < source->count; i++) {
        const Message *m = &source->messages[i];
        if (!store_append(dest, m->id, m->text)) {
            store_free(dest); // free what we already copied, dest goes back to empty
            return 0;
        }
    }
    return 1;
}
